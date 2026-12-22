"""Static-library identification: whole COFF sections (COMDATs) of candidate .LIB files placed in an image with every
relocation checked. Regenerates db/library.json.   python -I tools/libident.py [--trees]   (--trees: compare VC trees)

A section is located by its bytes with relocation fields masked; a placement counts only if
  * every REL32/DIR32 to a symbol of the same object agrees with the placement (and bytes) of that symbol's section,
  * every external name has one global address (over all accepted sections), imports hit the IAT slot or thunk of that name.
Seeds need a unique placement and >= MIN_FIXED unmasked bytes; short/ambiguous sections are accepted only when an accepted
section references them by name ("by reference"). Statement made: "these bytes and fixups equal the library member".
"""
import json, re, struct, sys
from collections import defaultdict
from multiprocessing import Pool
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import copy, functools
from pelib import MODULES, ROOT, compiled, mod

# --build=cd|patch101 describes a reference build; its databases go to build/workers/CENSUS/<build>/, the target's to db/
BUILD = next((a[8:] for a in sys.argv if a.startswith('--build=')), 'gog')
DB = ROOT / 'db' if BUILD == 'gog' else ROOT / 'build/workers/CENSUS' / BUILD


@functools.lru_cache(None)
def image(key):
    """module as the linker wrote it (post-link hand edits of the GOG duke_base undone)"""
    m = mod(key, BUILD)
    if BUILD == 'gog':
        b, hit = compiled(key, 0, m.size)
        if hit: m = copy.copy(m); m.img = b
    return m


T = Path('C:/tools')
VC = 'msvc6_sp5_pp'
MIN_FIXED = 14
CRT = lambda t, *n: [T / t / 'VC98/LIB' / x for x in n]
DX = lambda *n: [T / 'dx8sdk/lib' / x for x in n]
# one CRT per image (mixing LIBC and LIBCMT produces cross-variant bindings); the losing variant is the negative control
CAND = {'prism3d': ['LIBCMT.LIB', 'LIBCPMT.LIB', 'LIBCIMT.LIB', 'OLDNAMES.LIB', 'UUID.LIB'],
        'dukenukemmp': ['LIBCMT.LIB', 'LIBCPMT.LIB', 'MFC:NAFXCW.LIB', 'CTL3D32S.LIB', 'OLDNAMES.LIB', 'UUID.LIB'],
        'granny': ['LIBC.LIB', 'LIBCP.LIB', 'LIBCI.LIB'], 'ogg': ['LIBCMT.LIB']}
DLL = ['MSVCRT.LIB', 'MSVCPRT.LIB', 'COMSUPP.LIB', 'DELAYIMP.LIB', 'DX:dxguid.lib', 'DX:dinput8.lib', 'DX:dsound.lib', 'DX:dxerr8.lib',
       'DX:d3dxof.lib', 'DX:ksuser.lib', 'DX:strmiids.lib']


def paths(key, tree=VC):
    out = []
    for n in CAND.get(key, DLL):
        p = T / 'dx8sdk/lib' / n[3:] if n.startswith('DX:') else T / tree / 'VC98/MFC/LIB' / n[4:] if n.startswith('MFC:') else T / tree / 'VC98/LIB' / n
        if p.exists(): out.append(p)
    return out


class Obj:
    """i386 COFF object: secs[i] = dict(name, data, chars, rel=[(off, symidx, type)], sel), syms {idx: (name, value, sec, type, cls)}"""
    def __init__(s, d, name=''):
        s.name = name
        mach, ns, _, sp, n, opt, _ = struct.unpack_from('<HHIIIHH', d)
        if mach != 0x14c: raise ValueError
        st = d[sp + 18 * n:]
        cs = lambda o: st[o:st.index(b'\0', o)].decode('latin1')
        s.secs = [None]
        for i in range(ns):
            p = 20 + opt + 40 * i
            nm = d[p:p + 8].rstrip(b'\0').decode('latin1')
            _, _, size, raw, rp, _, nr, _, ch = struct.unpack_from('<IIIIIIHHI', d, p + 8)
            if nm[:1] == '/': nm = cs(int(nm[1:]))
            s.secs.append(dict(i=i + 1, name=nm, size=size, data=d[raw:raw + size] if raw and not ch & 0x80 else b'', chars=ch, sel=0,
                               rel=[struct.unpack_from('<IIH', d, rp + 10 * k) for k in range(nr)]))
        s.syms = {}; s.weak = {}; s.compid = None; k = 0
        while k < n:
            p = sp + 18 * k; raw = d[p:p + 8]
            nm = cs(struct.unpack_from('<I', raw, 4)[0]) if raw[:4] == b'\0\0\0\0' else raw.rstrip(b'\0').decode('latin1')
            v, sec, ty, cl, aux = struct.unpack_from('<IhHBB', d, p + 8)
            if nm == '@comp.id': s.compid = v
            s.syms[k] = (nm, v, sec, ty, cl)
            if cl == 105 and aux: s.weak[nm] = struct.unpack_from('<I', d, p + 18)[0]
            if cl == 3 and aux and 0 < sec <= ns and v == 0 and s.secs[sec]['chars'] & 0x1000 and nm == s.secs[sec]['name']:
                s.secs[sec]['sel'] = d[p + 18 + 14]
            k += 1 + aux


def members(path):
    d = Path(path).read_bytes()
    if d[:8] != b'!<arch>\n':
        yield Path(path).name, d; return
    p, ln = 8, b''
    while p + 60 <= len(d):
        nm = d[p:p + 16].decode('latin1').strip(); sz = int(d[p + 48:p + 58]); b = d[p + 60:p + 60 + sz]
        if nm == '//': ln = b
        elif nm != '/':
            if nm[0] == '/' and nm[1:].isdigit():
                o = int(nm[1:]); e = min(x for x in (ln.find(b'\0', o), ln.find(b'\n', o), len(ln)) if x >= 0); nm = ln[o:e].decode('latin1')
            yield nm.rstrip('/'), b
        p += 60 + sz + (sz & 1)


IMPNAME = lambda s: re.sub(r'@\d+$', '', s[7:] if s[:7] == '__imp__' else s[6:] if s.startswith('__imp_') else s[1:] if s[:1] == '_' else s)


class Sec:
    __slots__ = 'lib mem obj s data mask fixed anchor code cands'.split()

    def __init__(q, lib, mem, obj, s):
        q.lib, q.mem, q.obj, q.s, q.data = lib, mem, obj, s, s['data']
        n = len(q.data); mk = bytearray(b'\xff' * n)
        for o, _, t in s['rel']: mk[o:o + 4] = b'\0' * len(mk[o:o + 4])
        q.mask = bytes(mk); q.fixed = n - mk.count(0); q.code = bool(s['chars'] & 0x20)
        best = max(re.finditer(b'\xff+', q.mask), key=lambda r: r.end() - r.start(), default=None)
        q.anchor = (best.start(), best.end()) if best else None; q.cands = None

    def fits(q, m, va):
        n = len(q.data)
        if va < 0 or va + n > m.size: return False
        a = int.from_bytes(m.read(va, n), 'big'); b = int.from_bytes(q.data, 'big'); k = int.from_bytes(q.mask, 'big')
        return (a ^ b) & k == 0

    def locate(q, m, cap=400):
        out = []
        if q.anchor:
            a, e = q.anchor; pat = q.data[a:e]; lo, hi = m.text; p = m.img.find(pat, lo, hi)
            al = 1 << max(((q.s['chars'] >> 20) & 15) - 1, 0) if q.s['chars'] >> 20 & 15 else 16
            while p >= 0 and len(out) < cap:
                if (p - a) % al == 0 and p - a >= lo and q.fits(m, p - a): out.append(p - a)
                p = m.img.find(pat, p + 1, hi)
        q.cands = out


def thunk(m, va):
    return m.imports.get(m.u32(va + 2) - m.base) if m.img[va:va + 2] == b'\xff\x25' else None


def identify(m, libs):
    secs, defs = [], defaultdict(list)
    for lib in libs:
        for mem, b in members(lib):
            if b[:4] == b'\0\0\xff\xff': continue
            try: o = Obj(b, mem)
            except (ValueError, struct.error, IndexError): continue
            for s in o.secs[1:]:
                if s['name'].startswith(('.debug', '.drectve')) or not s['data']: continue
                q = Sec(lib.name, mem, o, s); s['q'] = q; secs.append(q)
            for nm, v, sec, ty, cl in o.syms.values():
                if cl == 2 and sec > 0 and 'q' in o.secs[sec]: defs[nm].append((o.secs[sec]['q'], v))
    slot = {}
    for r, (dll, n) in m.imports.items(): slot.setdefault(n, r)
    # section placement: id(q) -> va ; objects with internal references share placements
    place, bind, why, owner = {}, {}, {}, {}

    def check(q, va, new):
        """all relocs of q at va; extends new{q: va}, names{}; returns problem or None"""
        names = {}
        todo = [(q, va)]; new[q] = va
        while todo:
            q, va = todo.pop()
            if not q.fits(m, va): return 'bytes'
            for off, si, t in q.s['rel']:
                nm, v, sec, ty, cl = q.obj.syms[si]
                f = struct.unpack('<i', m.read(va + off, 4))[0]; a = struct.unpack_from('<i', q.data, off)[0]
                if t == 0x14: tgt = (f - a + va + off + 4) & 0xffffffff
                elif t == 6: tgt = (f - a - m.base) & 0xffffffff
                elif t == 7: tgt = (f - a) & 0xffffffff
                else: return f'type {t:#x}'
                if nm == '__except_list' or sec == -1:  # absolute symbols (value 0 / v)
                    if f - a != (0 if sec <= 0 and sec != -1 else v): return f'{nm} absolute'
                    continue
                if tgt >= m.size: return f'{nm} outside image'
                if sec > 0 and cl != 2 or sec > 0 and not q.obj.secs[sec]['sel']:
                    s2 = q.obj.secs[sec]; b2 = tgt - v
                    if 'q' not in s2:   # bss
                        if m.section_of(tgt) != '.data': return f'{nm} bss not in .data'
                        if s2.setdefault('bss', {}).setdefault(id(new), b2) != b2: return f'{nm} bss conflict'
                        continue
                    q2 = s2['q']
                    if new.get(q2, place.get(q2, b2)) != b2: return f'{nm} moves its section'
                    if q2 not in new and q2 not in place: new[q2] = b2; todo.append((q2, b2))
                if cl == 2 or sec <= 0:
                    if nm.startswith('__imp_'):
                        i = m.imports.get(tgt)
                        if i is None or IMPNAME(nm) != i[1] and not i[1].startswith('#') and nm[6:] != i[1]: return f'{nm} -> {i}'
                        continue
                    if cl == 105: nm = q.obj.syms[q.obj.weak[nm]][0]   # ??_E weak -> default ??_G
                    if names.setdefault(nm, tgt) != tgt or bind.get(nm, tgt) != tgt: return f'{nm} bound twice'
                    if nm not in defs and m.in_text(tgt) and q.code and '@' in nm and nm[:1] == '_' and cl == 2:   # stdcall import thunk
                        i = thunk(m, tgt)
                        if i and i[1][:1] != '#' and i[1] != IMPNAME(nm): return f'{nm} thunk {i}'
        for q2, v2 in new.items():
            for nm, v, sec, ty, cl in q2.obj.syms.values():
                if cl == 2 and sec == q2.s['i']:
                    if names.setdefault(nm, v2 + v) != v2 + v or bind.get(nm, v2 + v) != v2 + v: return f'defines {nm} elsewhere'
        return names

    def accept(q, va, reason):
        new = {}; r = check(q, va, new)
        if isinstance(r, str): bad[f'{q.lib}:{q.mem}:{q.s["name"]}@{va:#x}'] = r; return False
        for q2, v2 in new.items():
            if q2.code:
                same = next((q3 for q3 in secs_at.get(v2, ()) if q3.data == q2.data and q3.mask == q2.mask), q2)  # COMDAT twin / folded
                if same is not q2: twin.add(q2)
                for x in range(v2, v2 + len(q2.data)):
                    if owner.get(x, same) is not same: bad[f'{q.lib}:{q.mem}@{va:#x}'] = 'overlap'; return False
        for q2, v2 in new.items():
            place[q2] = v2; why[q2] = reason; secs_at[v2].append(q2)
            if q2.code and q2 not in twin: owner.update((x, q2) for x in range(v2, v2 + len(q2.data)))
        for n, t in r.items():
            if n not in bind: bind[n] = t; queue.append(n)
        return True

    bad, secs_at, queue, twin = {}, defaultdict(list), [], set()
    code = [q for q in secs if q.code]
    for q in code:
        if q.fixed >= 4: q.locate(m)
    for q in sorted(code, key=lambda q: -q.fixed):
        if q not in place and q.fixed >= MIN_FIXED and q.cands and len(q.cands) == 1: accept(q, q.cands[0], 'unique')
    while queue:
        n = queue.pop(); t = bind[n]
        for q, v in defs.get(n, []):
            if q not in place and accept(q, t - v, 'reference'): break
        if not queue:   # ambiguous seeds disambiguated by neighbours: same member already partly placed
            for q in code:
                if q in place or not q.cands or q.fixed < MIN_FIXED: continue
                good = [c for c in q.cands if c not in owner]
                if len(good) == 1: accept(q, good[0], 'unique-after')
            for q in code:  # short sections: need a relocation to a bound name, a placed neighbour, and only one such place
                if q in place or not q.cands or q.fixed >= MIN_FIXED: continue
                good = []
                for c in q.cands:
                    if c in owner or not any(x in owner for x in (*range(c - 16, c), *range(c + len(q.data), c + len(q.data) + 16))): continue
                    r = check(q, c, {})
                    if not isinstance(r, str) and any(n in bind for n in r): good.append(c)
                if len(good) == 1: accept(q, good[0], 'corroborated')
    return secs, {q: v for q, v in place.items() if q not in twin}, why, bind, bad


def run(a):
    key, libs = a; m = image(key)
    secs, place, why, bind, bad = identify(m, libs)
    rows = []
    for q, va in place.items():
        fn = sorted({(va + v, nm) for nm, v, sec, ty, cl in q.obj.syms.values() if sec == q.s['i'] and (cl == 2 or ty == 0x20 and (q.obj.compid or 0) >> 16 not in (0, 14, 15, 18)) and nm != q.s['name']}) if q.code else []
        lab = sorted({va + v for nm, v, sec, ty, cl in q.obj.syms.values() if sec == q.s['i'] and cl in (3, 6) and nm != q.s['name']}) if q.code else []
        rows.append(dict(module=key, rva=va, size=len(q.data), section=q.s['name'], lib=q.lib, member=q.mem.split('\\')[-1], why=why[q], fixed=q.fixed,
                         compid=q.obj.compid, names=[(hex(x), n) for x, n in fn], labels=[hex(x) for x in lab], code=q.code))
    return key, sorted(rows, key=lambda r: r['rva']), {k: v for k, v in bad.items()}, {n: v for n, v in bind.items()}


def main():
    if '--trees' in sys.argv:
        jobs = [(k, paths(k, t), t) for k in ('prism3d', 'dukenukemmp', 'granny', 'ogg', 'pmd') for t in
                ('msvc5_sp3', 'msvc6_rtm', 'msvc6_sp3', 'msvc6_sp4', 'msvc6_sp5', 'msvc6_sp5_pp', 'msvc6_sp6')]
        with Pool(24) as p:
            for (k, _, t), (_, rows, bad, _) in zip(jobs, p.map(run, [j[:2] for j in jobs], chunksize=1)):
                print(f'{k:12} {t:14} code sections {sum(r["code"] for r in rows):5} bytes {sum(r["size"] for r in rows if r["code"]):7} rejected {len(bad)}')
        return
    with Pool(17) as p: res = p.map(run, [(k, paths(k)) for k in MODULES], chunksize=1)
    DB.mkdir(exist_ok=True)
    with open(DB / 'library.json', 'w', newline='\n') as f:
        f.write('{"build": "%s", "trees": "%s", "note": "rva hex; whole-section matches incl. fixups; why=unique|unique-after|reference|corroborated",\n"sections": [\n' % (BUILD, VC))
        f.write(',\n'.join(json.dumps({**r, 'rva': hex(r['rva'])}) for _, rows, _, _ in res for r in rows))
        f.write('\n],\n"bindings": {\n' + ',\n'.join(f'{json.dumps(k)}: {json.dumps({n: hex(v) for n, v in sorted(b.items(), key=lambda t: t[1])})}' for k, _, _, b in res) + '\n}}\n')
    (ROOT / f'build/workers/CENSUS/libident_rejected_{BUILD}.json').write_text(json.dumps({k: b for k, _, b, _ in res}, indent=1))
    for k, rows, bad, _ in res:
        c = [r for r in rows if r['code']]
        print(f'{k:12} code sections {len(c):5} bytes {sum(r["size"] for r in c):7} data {sum(r["size"] for r in rows if not r["code"]):6} rejected {len(bad)}  libs', dict(__import__("collections").Counter(r['lib'] for r in c)))


if __name__ == '__main__': main()
