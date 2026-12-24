"""Assembler files of the original: build with a pinned NASM, whole-section comparison, and proof that the original was assembly there.

  python -I tools/nasm.py             evidence for every function of the assembler units
  python -I tools/nasm.py --control   every ordinary C++ function of p3shared offered as assembly must be refused (run by the gate)

The comparator (match.py) cannot tell assembly from C++: a compiled function copied into an .asm file gives the same bytes. So three more checks:
  origin()    does the ORIGINAL code at this address come from NASM? It never looks at the candidate.
  sections()  whole sections must agree, including alignment fill and constants that no code uses
  scan()      no data and no fixed image addresses in code, no included binaries, no unlisted assembler file
NASM writes COFF a little differently from cl. adapt() translates that and changes no compared byte outside relocated fields:
  functions have no type: every label of .text that is not local (name.label) becomes a function symbol
  references to labels of the same file go to the section symbol: they are moved to the label itself, so the comparator checks the object meant
"""
import bisect, functools, json, re, struct, subprocess, sys, tempfile
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, masm, match
from coff import Obj
from match import census, extents, functions, known, settle
from odis import MD
from pelib import mod, ROOT

UNITS = ROOT / 'config/units_simd.json'
OPTIONS = ['-f', 'win32', '-O1', '-w+error']


def units(): return json.loads(UNITS.read_text())['asm_units'] if UNITS.exists() else []


@functools.lru_cache
def program():
    p = json.loads(cc.LOCK.read_text())['nasm']
    if cc.sha(p['path']) != p['sha256']: raise SystemExit(f"{p['path']}: hash differs from config/toolchain.json")
    return p['path']


def assemble(src):
    """src: Path or source text"""
    with tempfile.TemporaryDirectory() as t:
        o = Path(t) / 'o.obj'
        if isinstance(src, str): f = Path(t) / 't.asm'; f.write_text(src, encoding='latin1')
        else: f = src.resolve()
        r = subprocess.run([program(), *OPTIONS, f'-i{f.parent}\\', str(f), '-o', str(o)], capture_output=True, text=True, stdin=subprocess.DEVNULL)
        if r.returncode or r.stderr.strip(): raise SystemExit(f'{src}: {r.stderr}')
        return o.read_bytes()


def adapt(data):
    o = Obj(data); labels = defaultdict(list)
    for y in o.symbols.values():
        if y.section > 0 and not y.name.startswith('.'):
            if o.sections[y.section - 1].name == '.text' and '.' not in y.name: y.type = 0x20      # NASM calls local labels function.label
            if o.sections[y.section - 1].name != '.text': labels[y.section].append(y)
    for s in o.sections:
        d = bytearray(s.data)
        for q in s.relocs:
            y = o.symbols[q.sym]
            if y.cls == 3 and y.value == 0 and labels.get(y.section):
                off, = struct.unpack_from('<I', d, q.off); c = [z for z in labels[y.section] if z.value <= off]
                if not c: raise SystemExit(f'reference to unnamed data at {y.name}+{off:#x}')
                z = max(c, key=lambda z: z.value); q.sym = z.index; struct.pack_into('<I', d, q.off, off - z.value)
        s.data = bytes(d)
    return o


def build():
    """[(unit, object)] of all assembler units, fresh; the ones of tools/masm.py too"""
    with ThreadPoolExecutor(4) as ex: return [*ex.map(lambda u: (u, adapt(assemble(ROOT / u['src']))), units()), *masm.build()]


def sections(fs, objs):
    """Compare whole sections. Text: from the first function; a stretch that is not reconstructed splits the unit into runs. Data: all of it."""
    out = []; names = known('p3shared'); m = mod('p3shared')
    for u, o in objs:
        mine = sorted((f for f in fs if f.unit == u['src']), key=lambda f: f.start); runs = []
        for f in mine:
            b = f.rva - f.start
            if runs and runs[-1][0] == b: runs[-1][2] = f.start + len(f.data)
            else: runs.append([b, f.start, f.start + len(f.data)])
        for b, lo, hi in runs:
            s = next(s for s in o.sections if s.name == '.text'); hole = {q.off + i for q in s.relocs for i in range(4)}; e = m.read(b + lo, hi - lo)
            bad = [i for i in range(lo, hi) if i not in hole and s.data[i] != e[i - lo] and not (i >= hi - 16 and set(s.data[i:hi]) == {0x90})]
            out.append((u['src'], '.text', b + lo, hi - lo, len(bad)))
        for s in o.sections:
            if s.name != '.data' or not s.data: continue
            at = {names[y.name][0] - y.value for y in o.symbols.values() if y.section == s.index and y.name in names}
            at |= {r - y.value for f in fs if f.unit == u['src'] for n, r in {**f.hints, **f.implied}.items() for y in o.symbols.values() if y.section == s.index and n == f"{u['src']}|{y.name}"}
            if len(at) != 1: out.append((u['src'], '.data', None, len(s.data), f'{len(at)} base addresses')); continue
            b = at.pop(); e = m.read(b, len(s.data)); out.append((u['src'], '.data', b, len(s.data), sum(x != y for x, y in zip(s.data, e)) + len(s.relocs)))
    return out


STORE = {0x00, 0x01, 0x08, 0x09, 0x10, 0x11, 0x18, 0x19, 0x20, 0x21, 0x28, 0x29, 0x30, 0x31, 0x38, 0x39, 0x88, 0x89}
FAR = 100      # cl leaves jumps long by mistake only at the edge of the range (117 to 127 bytes in all seven modules)


def habits(key, r, size):
    """(for NASM, for cl): instructions of the original that only one of the two encoders writes"""
    nasm = cl = 0
    for i in MD.disasm(mod(key).read(r, size), r):
        b = i.bytes
        if len(b) == 2 and len(i.operands) == 2 and all(o.type == 1 for o in i.operands):
            if b[0] in STORE: nasm += 1
            elif b[0] - 2 in STORE: cl += 1
        if i.group(1) and i.operands[0].type == 2 and r <= i.operands[0].imm < r + size:
            d = i.operands[0].imm - i.address - i.size
            if b[0] in (0x0f, 0xe9) and 0 <= d < FAR: nasm += 1
            if 0x70 <= b[0] < 0x80 and d >= 0: cl += 1                   # nasm -O1 leaves forward conditional jumps long
    return nasm, cl


NASM_DATA = 0x4a6cc, 0x4a824      # data with gaps of 0x90 (0x4a6ec, 0x4a748): only NASM fills data like that; ml writes 0, tasm nothing


@functools.lru_cache
def readers():
    """functions that read the NASM data (all of them lie in the range, see --neg)"""
    c = sorted(census()['p3shared']); m = mod('p3shared')
    return {c[bisect.bisect_right(c, x) - 1] for t, s in match.referers('p3shared').items() if NASM_DATA[0] <= t < NASM_DATA[1] for x in s if m.section_of(x) == '.text'}


@functools.lru_cache
def contributions(key='p3shared'):
    """Object files between two fills of 0xCC (linker) in which some function has NASM habits. cl fills its own functions with 0x90."""
    c = census()[key]; L = sorted(r for r, f in c.items() if f['size'] and not f.get('lib') and f['kind'] != 'import_thunk'); m = mod(key); runs = [[]]
    for i, r in enumerate(L):
        e = r + c[r]['size']; runs[-1].append(r); n = L[i + 1] if i + 1 < len(L) else e
        gap = m.read(e, min(max(n - e, 0), 16))
        if not (n - e < 16 and set(gap) <= {0x90}) or n == e and e not in c: runs.append([])
    out = []
    for run in runs:
        h = {r: habits(key, r, c[r]['size']) for r in run}
        if run and sum(a for a, _ in h.values()): out.append((run, h))
    return out


def origin(key, r):
    """Evidence that the original function at r was assembled by NASM, or the reason against it."""
    a, b = habits(key, r, extents(key)[r])
    if b: return False, f'{b} instructions as only cl writes them'
    if a: return True, f'own habits: {a}'
    n = sum(NASM_DATA[0] <= t < NASM_DATA[1] for t, s in match.referers(key).items() for x in s if r <= x < r + extents(key)[r]) if key == 'p3shared' else 0
    if n: return True, f'reads {n} constants of a NASM data section'
    for run, h in contributions(key):
        if r in h:
            if any(y for _, y in h.values()): return False, 'its object file has instructions as only cl writes them'
            i = run.index(r); near = [q for q in run if q in h and (h[q][0] or q in readers())]
            if near[0] < r < near[-1]: return True, f'between {near[0]:#x} and {near[-1]:#x} of one object file'
            if r < near[0] or r > near[-1]:
                return True, f'same object file as {(near[0] if r < near[0] else near[-1]):#x}, no boundary between'
    return False, 'no sign of NASM and not in an object file that has one'


DATA = r'\b(?:d[bwdqtoyz]|incbin)\b'


def scan(files=None, listed=None):
    """[(file, problem)] of the assembler sources. files: {path text: source text} for tests"""
    out = []
    if files is None: files = {p.relative_to(ROOT).as_posix(): p.read_text(encoding='latin1') for p in sorted((ROOT / 'src').rglob('*')) if p.suffix.lower() in ('.asm', '.inc', '.s')}
    listed = {u['src'] for u in units()} if listed is None else listed; ml = {u['src'] for u in masm.units()}; files = {p: t for p, t in files.items() if p not in ml}      # those: masm.scan
    for p, t in files.items():
        if p.endswith('.asm') and p not in listed: out.append((p, 'assembler file that is not in config/units_simd.json'))
        sect = 'code'                                                       # data is an error until a data section begins, also in include files
        for n, l in enumerate(t.splitlines(), 1):
            l = l.split(';')[0].lower()
            if m := re.match(r'\s*\[?\s*(?:section|segment)\s+(\S+)', l):
                sect = m[1].rstrip(']')
                if sect not in ('.text', '.data'): out.append((f'{p}:{n}', f'section {sect}'))
            elif 'section' in l or 'segment' in l: out.append((f'{p}:{n}', 'section change in a macro'))
            if 'incbin' in l or sect != '.data' and re.search(DATA, l): out.append((f'{p}:{n}', 'data in code'))
            if re.search(r'\b(?:0x10[0-9a-f]{6}|10[0-9a-f]{6}h|0x4[0-9a-f]{5})\b', l): out.append((f'{p}:{n}', 'fixed image address'))
    return out


def check(fns, objs):
    """problems of the assembler units after settle(); marks their functions"""
    other = {u['src'] for u in masm.units()}; ml = [x for x in objs if x[0]['src'] in other]; objs = [x for x in objs if x[0]['src'] not in other]
    mine = [f for f in fns if f.unit in {u['src'] for u, _ in objs}]; out = scan() + masm.check(fns, ml)
    for f in mine:
        f.asm = 'nasm'
        if f.state != 'STRICT': out.append((f'{f.unit}:{f.name}', f'{f.state} {f.why}')); continue
        ok, why = origin(f.module, f.rva); f.origin = why
        if not ok: out.append((f'{f.unit}:{f.name}', f'no evidence that the original was assembly: {why}'))
    if not any(f.state != 'STRICT' for f in mine): out += [(f'{x[0]} {x[1]}', f'whole section differs: {x[4]}') for x in sections(mine, objs) if x[4]]
    return out


def control():
    """C++ functions of p3shared (everything outside the assembler range) offered as assembly: none may be accepted"""
    c = census()['p3shared']; lo, hi = 0x2f6b0, 0x32b46
    pick = [r for r in sorted(c) if c[r]['kind'] == 'function' and not c[r].get('lib') and not lo <= r < hi]
    bad = [(hex(r), w) for r in pick for ok, w in [origin('p3shared', r)] if ok]; far = [hex(r) for r in readers() if not lo <= r < hi]
    print(f'C++ functions refused as assembly: {len(pick) - len(bad)}/{len(pick)}'); [print('  ACCEPTED', *b) for b in bad]; [print('  reads assembler constants', r) for r in far]
    return 0 if len(pick) > 1000 and not bad and not far else 1


def main(a):
    if a == ['--control']: return control()
    if a: raise SystemExit(__doc__)
    objs = build(); fs = settle([f for u, o in objs for f in functions(o, u['module'], u['src'])]); bad = check(fs, objs)
    for f in sorted(fs, key=lambda f: f.rva or 0): print(f'{f.state:<9}{f.rva or 0:#8x} {len(f.data):5} {f.name:<40}{getattr(f, "origin", f.why)}')
    for x in bad: print('PROBLEM', *x)
    n = [f for f in fs if f.state == 'STRICT']; print(len(n), 'strict,', sum(extents(f.module)[f.rva] for f in n), 'bytes'); return 1 if bad else 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
