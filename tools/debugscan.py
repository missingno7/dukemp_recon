"""Hunt debug information and extra exports in files, directories and archives.

  python -I tools/debugscan.py PATH... [--json OUT.jsonl] [--work DIR] [--quiet]
  python -I tools/debugscan.py research/relatives assets/dnmp_101.exe ... --db db/relatives.json   (.jsonl inputs are reused)

Recurses into everything 7-Zip opens and into CAB/ZIP/RAR/MSI data appended to installers. Nothing is executed.
FLAG = a PE with COFF symbols or a COFF/CodeView/FPO/MISC debug directory or an NBxx/RSDS record, or a real
PDB/MAP/DBG/SYM/LIB/EXP/OBJ file (content checked, so game .map/.obj assets do not count). Exports alone never flag.
Containers that could not be opened are listed as UNOPENED, so a clean result has a stated scope.
"""
import argparse, datetime, hashlib, json, os, re, shutil, struct, subprocess, sys, tempfile, site, zlib
from pathlib import Path
site.addsitedir(site.getusersitepackages())
import pefile

SEVENZIP = r'C:\Program Files\7-Zip\7z.exe'
ARCH_EXT = {'.zip', '.rar', '.7z', '.iso', '.cab', '.msi', '.msp', '.gz', '.tar', '.bz2', '.xz', '.hdr', '.img', '.sfx'}
SYM_EXT = {'.pdb', '.map', '.dbg', '.sym', '.lib', '.exp', '.obj', '.ilk', '.pch'}
MANGLED_RE = re.compile(rb'(?<![\w?@$])\?[\w?@$]{3,250}@[\w@$?]*[A-Z@]Z?(?=\0)')
SRC_RE = re.compile(rb'(?:[A-Za-z]:\\|\.\.\\)[\w\\ .\-]{1,160}?\.(?:cpp|cxx|hpp|inl|c|h|asm)(?![\w.])')
CV_RE = re.compile(rb'(?:NB10|RSDS)[^\0]{4,24}?([A-Za-z0-9_:\\.\- ]{1,200}\.pdb)\0', re.I | re.S)


def rich(d):
    e = d.find(b'Rich', 0x80, 0x400)
    if e < 0: return []
    k, out, p = struct.unpack_from('<I', d, e + 4)[0], [], e - 8
    while p > 0x40:
        a, b = (x ^ k for x in struct.unpack_from('<II', d, p))
        if a == 0x536e6144: break
        if a or b: out.append([a >> 16, a & 0xffff, b])
        p -= 8
    return out[::-1]


def scan_pe(d):
    pe = pefile.PE(data=d, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT'],
                                           pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_DEBUG']])
    fh, oh = pe.FILE_HEADER, pe.OPTIONAL_HEADER
    debug, cv = [], []
    for x in getattr(pe, 'DIRECTORY_ENTRY_DEBUG', []):
        s = x.struct
        blob = d[s.PointerToRawData:s.PointerToRawData + s.SizeOfData]
        debug.append([s.Type, s.SizeOfData])
        if s.Type == 2 and blob[:2] in (b'NB', b'RS'):
            sig = blob[:4].decode('latin1')
            path = ''
            if sig in ('NB10', 'RSDS'):
                path = blob[16 if sig == 'NB10' else 24:].split(b'\0')[0].decode('latin1')
            cv.append([sig, path])
        elif s.Type == 4:
            m = re.search(rb'[\w\\:. \-]+\.(?:dbg|exe|dll)', blob, re.I)
            if m: cv.append(['MISC', m[0].decode('latin1')])
    if not cv:  # record without a debug directory
        cv = [['stray', m[1].decode('latin1')] for m in CV_RE.finditer(d)][:4]
    exp = getattr(pe, 'DIRECTORY_ENTRY_EXPORT', None)
    names = [s.name.decode('latin1') for s in exp.symbols if s.name] if exp else []
    text = next((s for s in pe.sections if s.Name.rstrip(b'\0') in (b'.text', b'CODE')), None)
    rec = dict(time=datetime.datetime.fromtimestamp(fh.TimeDateStamp, datetime.timezone.utc).strftime('%Y-%m-%d %H:%M:%S'),
               linker=f'{oh.MajorLinkerVersion}.{oh.MinorLinkerVersion:02}', dll=bool(fh.Characteristics & 0x2000),
               export_name=exp.name.decode('latin1') if exp and exp.name else None,
               exports=len(exp.symbols) if exp else 0, mangled=sum(n.startswith('?') for n in names),
               coff_symbols=fh.NumberOfSymbols if fh.PointerToSymbolTable else 0,
               debug=debug, codeview=cv, rich=rich(d),
               source_paths=sorted({m[0].decode('latin1') for m in SRC_RE.finditer(d)}),
               rtti=len(re.findall(rb'\.\?A[VU]\w', d)), names=names)
    if text:
        raw = d[text.PointerToRawData:text.PointerToRawData + min(text.SizeOfRawData, text.Misc_VirtualSize)]
        rec.update(text_size=text.Misc_VirtualSize, text_sha256=hashlib.sha256(raw).hexdigest())
    rec['flag'] = bool(rec['coff_symbols'] or cv or any(t in (1, 2, 3, 4) for t, _ in debug))
    return rec


def real_symbol_file(ext, head):
    if ext == '.pdb': return head.startswith(b'Microsoft C/C++') or head.startswith(b'BSJB')
    if ext == '.map': return b'Timestamp is' in head or b'Publics by Value' in head
    if ext == '.dbg': return head[:2] == b'DI'
    if ext in ('.lib', '.exp'): return head.startswith(b'!<arch>') or head[:2] == b'\x4c\x01'
    if ext in ('.obj', '.pch'): return head[:2] in (b'\x4c\x01', b'VC')
    if ext == '.ilk': return head.startswith(b'Microsoft Linker')
    return True  # .sym: report whatever it is


def embedded(d):
    """(suffix, start, end) of containers appended to a PE installer."""
    out = []
    for m in re.finditer(rb'MSCF\0\0\0\0', d):
        n = struct.unpack_from('<I', d, m.start() + 8)[0]
        if 64 < n <= len(d) - m.start(): out.append(('cab', m.start(), m.start() + n))
    for suffix, sig in (('zip', b'PK\x03\x04'), ('rar', b'Rar!\x1a\x07'), ('7z', b"7z\xbc\xaf'\x1c")):
        i = d.find(sig, 0x1000)
        if i >= 0: out.append((suffix, i, len(d)))
    for m in re.finditer(re.escape(b'\xd0\xcf\x11\xe0\xa1\xb1\x1a\xe1') + rb'\0{16}', d):
        out.append(('msi', m.start(), len(d)))
    m = re.search(rb'\x1f\x8b\x08[\0\x08]', d[0x1000:])  # WinPatch-style gzip payload
    if m: out.append(('gz', 0x1000 + m.start(), len(d)))
    return out


def inner_pes(d):
    """Offsets of PE images stored raw inside an unrecognised payload (patch data, installer streams)."""
    for m in re.finditer(b'MZ', d):
        a = m.start()
        if a + 0x40 < len(d):
            e = struct.unpack_from('<I', d, a + 0x3c)[0]
            if 0x40 <= e < 0x1000 and d[a + e:a + e + 6] == b'PE\0\0\x4c\x01': yield a


def pe_end(d, a):
    """End of a carved image: last section / symbol table / debug data."""
    pe = pefile.PE(data=d[a:a + 0x4000000], fast_load=True)
    end = max((s.PointerToRawData + s.SizeOfRawData for s in pe.sections), default=0x1000)
    sym, n = pe.FILE_HEADER.PointerToSymbolTable, pe.FILE_HEADER.NumberOfSymbols
    if sym and a + sym + n * 18 + 4 <= len(d):
        end = max(end, sym + n * 18 + struct.unpack_from('<I', d, a + sym + n * 18)[0])
    return a + end + 0x40000  # slack: CodeView is usually appended after the sections


def winpatch(raw):
    """Files literally carried by a Sunstorm "WinPatch" installer, or None.
    gzip payload of records: 'file\\0\\0\\0\\0' u16 namelen name ..., 'oldptch\\0' u32 old u32 new u32 len,
    'newptch\\0' u32 new u32 len <data>. Old-file copies are unavailable and stay as zero holes."""
    g = re.search(rb'\x1f\x8b\x08\0', raw)
    if not g or b'WinPatch' not in (d := zlib.decompressobj(31).decompress(raw[g.start():]))[:64]: return None
    heads = []
    for m in re.finditer(rb'file\0\0\0\0', d):
        n = struct.unpack_from('<H', d, m.end())[0]
        name = d[m.end() + 2:m.end() + 2 + n]
        if 4 < n < 260 and re.fullmatch(rb'[\w \\.\-]+\0', name):
            heads.append((m.start(), name[:-1].decode(), m.end() + 2 + n))
    tag = re.compile(rb'(oldptch|newptch)\0')
    for i, (_, name, p) in enumerate(heads):
        end = heads[i + 1][0] if i + 1 < len(heads) else len(d)
        chunks, size = [], 0
        while m := tag.search(d, p, end):
            if m[1] == b'oldptch':
                _, new, n = struct.unpack_from('<III', d, m.end()); p = m.end() + 12
            else:
                new, n = struct.unpack_from('<II', d, m.end()); chunks.append((new, d[m.end() + 8:m.end() + 8 + n])); p = m.end() + 8 + n
            size = max(size, new + n)
        img = bytearray(size)
        for off, blob in chunks: img[off:off + len(blob)] = blob
        yield name, bytes(img), sum(len(b) for _, b in chunks)


class Scan:
    def __init__(self, work):
        self.work, self.records, self.unopened, self.seen, self.n = work, [], [], set(), 0

    def extract(self, path):
        self.n += 1
        dst = self.work / f'x{self.n}'
        dst.mkdir()
        r = subprocess.run([SEVENZIP, 'x', '-y', '-bd', '-p-', f'-o{dst}', '--', str(path)], capture_output=True, stdin=subprocess.DEVNULL)
        ok = any(f for _, _, f in os.walk(dst))
        return dst if ok else None, r.returncode

    def patch(self, files, shown):
        for name, img, literal in files:
            rec = dict(path=f'{shown}!winpatch/{name}', kind='patchfile', size=len(img), literal=literal,
                       sha256=None, mangled_strings=sorted({m[0].decode() for m in MANGLED_RE.finditer(img)}),
                       source_paths=sorted({m[0].decode('latin1') for m in SRC_RE.finditer(img)}),
                       codeview=[['NB11', 'trailer present, data partial']] if re.search(rb'NB11....\Z', img, re.S) else [])
            rec['flag'] = bool(rec['codeview'])
            self.records.append(rec)

    def walk(self, path, shown, depth=0):
        if path.is_dir():
            for p in sorted(path.iterdir()):
                if not p.is_symlink(): self.walk(p, f'{shown}/{p.name}', depth)
            return
        ext = path.suffix.lower()
        size = path.stat().st_size
        with path.open('rb') as f: head = f.read(4096)
        is_pe = head[:2] == b'MZ' and len(head) > 64
        if ext in SYM_EXT and real_symbol_file(ext, head):
            self.records.append(dict(path=shown, kind='symfile', size=size, sha256=sha(path), flag=True))
        is_container = ext in ARCH_EXT or head[:4] in (b'PK\x03\x04', b'Rar!', b'MSCF', b'ISc(', b'\xd0\xcf\x11\xe0') \
            or head[:6] == b"7z\xbc\xaf'\x1c"
        if is_pe:
            d = path.read_bytes()
            h = hashlib.sha256(d).hexdigest()
            try: self.records.append(dict(path=shown, kind='pe', size=size, sha256=h, **scan_pe(d)))
            except pefile.PEFormatError: is_pe = False
            if is_pe and depth < 6 and h not in self.seen:
                self.seen.add(h)
                if files := list(winpatch(d) or []):
                    self.patch(files, shown)
                    return
                for i, (suffix, a, b) in enumerate([] if b'NullsoftInst' in d else embedded(d)):
                    self.n += 1
                    blob = self.work / f'c{self.n}.{suffix}'
                    blob.write_bytes(d[a:b])
                    self.walk(blob, f'{shown}!{suffix}@{a:#x}', depth + 1)
                if b'NullsoftInst' in d:
                    dst, rc = self.extract(path)
                    if dst: self.walk(dst, shown + '!nsis', depth + 1)
                    if not dst or rc > 1: self.unopened.append([shown, f'NSIS: 7-Zip rc={rc}'])
                elif re.search(rb'ISc\(|Inno Setup Setup Data|WiseMain', d):
                    self.unopened.append([shown, 'installer stub (InstallShield cab/Inno/Wise): payload may be unread'])
            return
        if is_container and depth < 6 and size > 0:
            dst, rc = self.extract(path)
            if dst: self.walk(dst, shown + '!', depth + 1)
            if not dst or rc > 1: self.unopened.append([shown, f'7-Zip rc={rc}' + ('' if dst else ', nothing extracted')])
            return
        if 4096 < size < 1 << 28 and depth < 6:
            d = path.read_bytes()
            for a in list(inner_pes(d))[:200]:
                try:
                    blob = d[a:pe_end(d, a)]
                    self.records.append(dict(path=f'{shown}!pe@{a:#x}', kind='pe', size=None, carved=True,
                                             sha256=hashlib.sha256(blob).hexdigest(), **scan_pe(blob)))
                except (pefile.PEFormatError, struct.error):
                    self.unopened.append([f'{shown}!pe@{a:#x}', 'carved image unparsable (patch delta or packed data)'])


def sha(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''): h.update(block)
    return h.hexdigest()


# research/relatives/<dir> (or an assets installer) -> (game, build)
GAMES = {'18wos-across-america-demo': ('18 WoS: Across America', 'demo'), 'ets-pedal-to-the-metal': ('18 WoS: Pedal to the Metal', 'demo (2004-11 build)'),
         'pttm-demo': ('18 WoS: Pedal to the Metal', 'demo (2004-08 disc)'), 'pttm-patch': ('18 WoS: Pedal to the Metal', 'patch 1.07'),
         'convoy': ('18 WoS: Convoy', 'demo'), 'haulin': ("18 WoS: Haulin'", 'demo'), 'hunting-unlimited-2': ('Hunting Unlimited 2', 'demo'),
         'hunting-unlimited-3': ('Hunting Unlimited 3', 'demo'), 'oceandive': ('OceanDive', 'demo'), 'deer-drive': ('Deer Drive', 'demo'),
         'ht18wos-patch': ('Hard Truck: 18 WoS', 'patch 1.2 (2002-11)'), 'dnmp_101': ('Duke Nukem: Manhattan Project', 'patch 1.01'),
         'dnmp_demo': ('Duke Nukem: Manhattan Project', 'demo 1.01'), 'dnmp_editor': ('Duke Nukem: Manhattan Project', 'editor 1.01'),
         'assets/duke/': ('Duke Nukem: Manhattan Project', 'CD 1.0.0')}


def write_db(out, records):
    rows = set()
    for r in records:
        hit = next((v for k, v in GAMES.items() if k in r['path']), None)
        if not hit or r['kind'] == 'symfile': continue
        module = re.split(r'[/!\\\\]', r['path'])[-1]
        if re.match(r'_[0-9A-F]{32}$', module): module = r.get('export_name') or module  # MSI cab keys
        if module.lower().startswith(('msvc', 'zlib', 'libpng', 'libjpeg')): continue
        for kind, names in (('export', r.get('names', ())), ('patch_literal', r.get('mangled_strings', ()))):
            for n in names: rows.add((*hit, module.lower().rstrip('1'), n, kind))
    with out.open('w', encoding='utf-8') as f:
        f.write('[\n' + ',\n'.join(json.dumps(dict(zip(('game', 'build', 'module', 'name', 'kind'), r))) for r in sorted(rows)) + '\n]\n')
    print(f'# {out}: {len(rows)} rows')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('paths', nargs='+', type=Path)
    ap.add_argument('--json', type=Path)
    ap.add_argument('--work', type=Path, help='temp extraction root')
    ap.add_argument('--quiet', action='store_true', help='print flagged and unopened items only')
    ap.add_argument('--db', type=Path, help='write one {game, build, module, name, kind} row per exported or literal name')
    a = ap.parse_args()
    if a.work: a.work.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix='debugscan-', dir=a.work))
    s = Scan(work)
    try:
        for p in a.paths:
            if p.suffix == '.jsonl':  # reuse an earlier --json result instead of unpacking again
                for r in map(json.loads, p.read_text(encoding='utf-8').splitlines()):
                    if r['kind'] == 'unopened': s.unopened.append([r['path'], r['why']])
                    else: s.records.append(r)
            else: s.walk(p, p.as_posix())
    finally:
        # archive members often carry the read-only bit
        shutil.rmtree(work, onerror=lambda f, p, e: (os.chmod(p, 0o700), f(p)))
    if a.json:
        with a.json.open('w', encoding='utf-8') as f:
            for r in s.records: f.write(json.dumps(r) + '\n')
            for p, why in s.unopened: f.write(json.dumps(dict(path=p, kind='unopened', why=why)) + '\n')
    if a.db: write_db(a.db, s.records)
    for r in s.records:
        if a.quiet and not r['flag']: continue
        mark = 'FLAG' if r['flag'] else '    '
        if r['kind'] == 'patchfile':
            print(f"{mark} {r['path']}  size {r['size']} literal {r['literal']} mangled {len(r['mangled_strings'])} "
                  f"cv {r['codeview']} src {len(r['source_paths'])}")
        elif r['kind'] == 'symfile':
            print(f"{mark} {r['path']}  symbol file, {r['size']} bytes")
        else:
            print(f"{mark} {r['path']}  {r['time']} link {r['linker']} size {r['size']} exp {r['exports']}/{r['mangled']}m"
                  f" coff {r['coff_symbols']} dbg {[t for t, _ in r['debug']]} cv {r['codeview']}"
                  f" src {len(r['source_paths'])} rtti {r['rtti']} sha {r['sha256'][:12]}")
    for p, why in s.unopened: print('UNOPENED', p, why)
    print(f"# {sum(r['kind'] == 'pe' for r in s.records)} PE, {sum(r['flag'] for r in s.records)} flagged, {len(s.unopened)} unopened")


if __name__ == '__main__':
    sys.stdout.reconfigure(errors='replace')
    main()
