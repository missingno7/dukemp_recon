"""Assembler files of the original that were made with MASM (Bink part of granny.dll): build with a pinned ml.exe, comparison of whole sections, proof of the origin.

  python -I tools/masm.py             evidence for every function of the MASM files
  python -I tools/masm.py --control   every function of all modules is offered; only the listed ones may be accepted (run by the gate)

The rules are the ones of tools/nasm.py; the evidence is another one. origin() reads only the ORIGINAL. All of these must hold:
  1. the linker's record (Rich header) names objects of a MASM version from which no library object of the module comes: the module has assembler files of its own
  2. the function saves ds or es together with the general registers in its first instructions, and at least two exits each restore the same registers in reverse
     order: `proc uses`, which writes the restore out at every ret. VC6 never saves a segment register
  3. data stands in the code section directly behind the last instruction, without filler: the object goes on after the function. VC6 puts no data there and pads its functions
A function that lacks one of them stays open, also when it probably is assembly. The pinned ml.exe is 6.15.8803; the record says 6.14.8444, which is not at hand.
"""
import bisect, functools, json, re, struct, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, match
from coff import Obj
from match import census, extents, functions, settle
from odis import MD
from pelib import MODULES, ROOT, mod

UNITS = ROOT / 'config/units_simd.json'
OPTIONS = ['/nologo', '/c', '/coff', '/WX']
MASM = {14, 15, 18}                                                         # product numbers of MASM 6.13, 6.14 (two) in the Rich header
SEGMENT = {'ds', 'es'}


def units(): return json.loads(UNITS.read_text()).get('masm_units', []) if UNITS.exists() else []


@functools.lru_cache
def program():
    p = json.loads(cc.LOCK.read_text())['masm']
    if cc.sha(p['path']) != p['sha256']: raise SystemExit(f"{p['path']}: hash differs from config/toolchain.json")
    return p['path']


def assemble(src):
    """src: Path or source text"""
    with tempfile.TemporaryDirectory() as t:
        (Path(t) / 't.asm').write_bytes(src.encode('latin1') if isinstance(src, str) else src.read_bytes())
        r = subprocess.run([program(), *OPTIONS, '/Foo.obj', 't.asm'], cwd=t, capture_output=True, text=True, stdin=subprocess.DEVNULL)
        if r.returncode: raise SystemExit(f'{src if isinstance(src, Path) else "text"}: {r.stdout}{r.stderr}')
        return (Path(t) / 'o.obj').read_bytes()


def load(src):
    """Object of a MASM file. code_end: where the last function ends and the text begins, measured by assembling the file without its text. sections() compares all of it."""
    t = src if isinstance(src, str) else src.read_text(encoding='latin1'); o = Obj(assemble(src))
    bare = Obj(assemble(re.sub(r'(?mi)^[ \t]+db[ \t].*$', '', t))); o.code_end = len(next(s.data for s in bare.sections if s.name == '.text')); return o


def build(): return [(u, load(ROOT / u['src'])) for u in units()]


@functools.lru_cache
def record(key):
    """{(product, build): objects} of the Rich header"""
    b = Path(mod(key).path).read_bytes(); e = b.find(b'Rich', 0x40, 0x400); out = {}
    if e < 0: return out
    x, = struct.unpack_from('<I', b, e + 4); a = next((p for p in range(e - 4, 0x3c, -4) if struct.unpack_from('<I', b, p)[0] ^ x == 0x536e6144), None)
    for p in range(a + 16, e, 8) if a else (): v, n = struct.unpack_from('<II', b, p); out[(v ^ x) >> 16, (v ^ x) & 0xffff] = n ^ x
    return out


@functools.lru_cache
def library():
    """{module: {(product, build)}} of the library objects found in the module"""
    out = {}
    for r in json.loads((ROOT / 'db/library.json').read_text())['sections']: c = r['compid'] or 0; out.setdefault(r['module'], set()).add((c >> 16, c & 0xffff))
    return out


def saves(key, r):
    """(registers saved at the start, number of exits) when every exit restores them in reverse order, or None"""
    f = census()[key][r]; I = list(MD.disasm(mod(key).read(r, f['code']), r)); n = 0
    while n < len(I) and I[n].mnemonic == 'push' and I[n].operands[0].type == 1: n += 1
    regs = [i.op_str for i in I[:n]]; ends = [k for k, i in enumerate(I) if i.mnemonic == 'ret']; back = [('pop', x) for x in reversed(regs)]
    if not regs or not ends or any([(i.mnemonic, i.op_str) for i in I[max(k - n, 0):k]] != back for k in ends): return None
    return regs, len(ends)


def data_behind(key, r):
    """size of the data directly behind the function up to the next one; 0 when filler or code follows"""
    c = sorted(census()[key]); e = r + census()[key][r]['size']; i = bisect.bisect_right(c, r); m = mod(key)
    b = m.read(e, (c[i] if i < len(c) else e) - e)
    return len(b) if b and b[0] not in (0x90, 0xcc) and len(set(b)) > 1 else 0


def origin(key, r):
    """Evidence that the original function at r comes from a MASM file, or the reason against it."""
    own = [k for k in record(key) if k[0] in MASM and k not in library().get(key, ())]
    if not own: return False, 'the module has no MASM objects of its own'
    s = saves(key, r)
    if not s or not SEGMENT & set(s[0]) or s[1] < 2: return False, 'no sign of proc uses with segment registers'
    n = data_behind(key, r)
    if not n: return False, 'no data directly behind the function'
    return True, f'saves {" ".join(s[0])}, {s[1]} exits, {n} bytes of data behind, MASM objects: {sum(record(key)[k] for k in own)}'


NEVER = r'''(?<![\w.])(?:d[wdfqt]|s?byte|s?word|s?dword|[fqot]word|tbyte|real(?:4|8|10)|incbin|include|includelib|macro|textequ|catstr|substr|instr|rept|repeat|while|for|forc|irpc?|
    struct?|union|record|typedef|invoke|segment|section|org|align|even|equ|goto|\.data\??|\.const|\.stack|option|comment)\b(?!\s+ptr\b)|='''


def scan(files=None):
    """[(file, problem)] of the MASM sources: only instructions inside proc and plain text outside. files: {path text: source text} for tests"""
    out = []
    if files is None: files = {u['src']: (ROOT / u['src']).read_text(encoding='latin1') for u in units()}
    for p, t in files.items():
        inside = False; ended = False
        for n, l in enumerate(t.splitlines(), 1):
            text = re.findall(r'"([^"]*)"', l); l = re.sub(r'"[^"]*"', '""', l).split(';')[0].lower().strip()
            if m := re.match(r'(?:\w+\s+)?db\s+(.*)', l):
                items = [x.strip() for x in m[1].split(',')]
                ended = True
                if inside or not all(x in ('""', '13', '10', '0') for x in items) or not all(32 <= ord(c) < 127 for x in text for c in x): out.append((f'{p}:{n}', 'data in code'))
                continue
            if text: out.append((f'{p}:{n}', 'text in an instruction'))
            if re.search(r'(?<![\w.])db\b', l) or re.search(NEVER, l, re.X): out.append((f'{p}:{n}', 'data, macro or section change'))
            if re.search(r'\b(?:0*10[0-9a-f]{6}h|0*4[0-9a-f]{5}h)\b', l): out.append((f'{p}:{n}', 'fixed image address'))
            if re.match(r'\w+\s+proc\b', l):
                inside = True
                if ended: out.append((f'{p}:{n}', 'a function behind text'))
            if re.match(r'\w+\s+endp\b', l): inside = False
    return out


def sections(fs, objs):
    """[(file, problem)]: the whole code section, text behind the code included, must be the original's and reach up to the next object; no other section has content"""
    out = []
    for u, o in objs:
        base = {f.rva - f.start for f in fs if f.unit == u['src']}
        if len(base) != 1: out.append((u['src'], f'{len(base)} base addresses')); continue
        b = base.pop(); key = u['module']
        for s in o.sections:
            if s.name.startswith(('.debug', '.drectve')) or not s.data: continue
            hole = {q.off + i for q in s.relocs for i in range(4)}
            if s.name != '.text': out.append((u['src'], f'section {s.name}')); continue
            if any(x != y and i not in hole for i, (x, y) in enumerate(zip(s.data, mod(key).read(b, len(s.data))))): out.append((u['src'], 'whole section differs'))
            e = b + len(s.data); c = sorted(census()[key]); i = bisect.bisect_left(c, e); gap = mod(key).read(e, (c[i] if i < len(c) else e) - e)
            if set(gap) - {0x90, 0xcc} or len(gap) > 15: out.append((u['src'], f'{len(gap)} bytes behind the section are not explained'))
    return out


def check(fns, objs):
    """problems of the MASM files after settle(); marks their functions"""
    mine = [f for f in fns if f.unit in {u['src'] for u, _ in objs}]; out = scan()
    for f in mine:
        f.asm = 'masm'
        if f.state != 'STRICT': out.append((f'{f.unit}:{f.name}', f'{f.state} {f.why}')); continue
        ok, why = origin(f.module, f.rva); f.origin = why
        if not ok: out.append((f'{f.unit}:{f.name}', f'no evidence that the original was assembly: {why}'))
    if not any(f.state != 'STRICT' for f in mine): out += sections(mine, objs)
    return out


def control():
    """all functions of all modules, library code included, are offered: only functions of the listed files may be accepted"""
    want = {(f.module, f.rva) for f in settle([f for u, o in build() for f in functions(o, u['module'], u['src'])])}
    got = {(k, r) for k in MODULES for r, f in census()[k].items() if f['size'] and origin(k, r)[0]}; n = sum(len(census()[k]) for k in MODULES)
    print(f'functions refused as MASM: {n - len(got)}/{n}, accepted: {len(got)}, all listed: {got <= want}'); [print('  ACCEPTED', k, hex(r)) for k, r in sorted(got - want)]
    return 0 if n > 10000 and got <= want else 1


def main(a):
    if a == ['--control']: return control()
    if a: raise SystemExit(__doc__)
    objs = build(); fs = settle([f for u, o in objs for f in functions(o, u['module'], u['src'])]); bad = check(fs, objs)
    for f in fs: print(f'{f.state:<9}{f.rva or 0:#8x} {len(f.data):5} {f.name:<30}{getattr(f, "origin", f.why)}')
    for x in bad: print('PROBLEM', *x)
    return 1 if bad else 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
