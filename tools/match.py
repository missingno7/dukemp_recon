"""Strict function comparator: compiled COFF object vs oracle module.

  python -I tools/match.py MODULE FILE.cpp [-f NAME-SUBSTRING] [-v] [--profile P]     try a candidate (diagnostic, fresh compile)

A function is identified by its decorated name: export, pmd debug symbol, or config/symbols.json. States:
  STRICT            every byte of the COMDAT (own padding included) equal, relocation sites equal, every target proven
  RELOC_NORMALIZED  bytes equal, but the listed targets have no independent proof yet
  MISMATCH / UNPLACED
Proven target: import slot or export of that exact name; debug symbol; registered binding (config/symbols.json with evidence);
literal or float constant whose content equals the oracle; a function that itself matches at that address (fixed point over
the build); a data symbol to which two or more different functions assign the same address, one address per symbol and one symbol per address.
"""
import functools, json, re, struct, sys
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import compiled, mod, ROOT
from coff import Obj
import cc

PROFILES = {'dll': ['-O2', '-G6', '-MD', '-W3'], 'exe': ['-O2', '-G6', '-MT', '-W3']}
DIR32, DIR32NB, REL32 = 6, 7, 0x14
PRIVATE = re.compile(r'^(\?\?_C@|__real@|\$SG|_?\$T|\$L)')                              # compiler-private symbols: no name to bind, so compare contents


@functools.lru_cache(None)
def known(key):
    """decorated name -> (rva, evidence)"""
    m = mod(key); d = {}
    p = ROOT / 'db/pmd_symbols.json'
    if key == 'pmd' and p.exists():
        for s in json.loads(p.read_text())['symbols']: s['rva'] and d.setdefault(s['name'], (int(s['rva'], 16), 'codeview'))
    for _, r, n in m.exports:
        if n: d[n if n[0] == '?' else '_' + n] = (r, 'export')
    for r, (dll, n) in m.imports.items(): d['__imp_' + (n if n[0] in '?_' and n[0] == '?' else '_' + n)] = (r, 'import')
    lib = ROOT / 'db/library.json'                                                   # symbols bound by relocated whole-section library matches
    if lib.exists():
        for n, r in json.loads(lib.read_text(encoding='utf-8'))['bindings'].get(key, {}).items(): d.setdefault(n, (int(r, 16), 'library'))
    for r, f in census()[key].items():
        if f['kind'] == 'import_thunk':
            s = struct.unpack_from('<I', m.read(r, 6), 2)[0] - m.base
            if s in m.imports: n = m.imports[s][1]; d.setdefault(n if n[0] == '?' else '_' + n, (r, 'import thunk'))
    for p in sorted((ROOT / 'config').glob('symbols*.json')):                         # symbols.json: generators; symbols_<lane>.json: one per writer
        for n, v in json.loads(p.read_text()).get(key, {}).items():
            r = int(v['rva'], 16)
            if n in d and d[n][0] != r: raise SystemExit(f'{key}: binding {n} contradicts {d[n]}')
            d[n] = (r, 'binding: ' + v['evidence'])
    return d


@dataclass
class Fn:
    module: str; name: str; data: bytes; relocs: list; unit: str = ''
    rva: int = None; state: str = 'UNPLACED'; why: str = ''; implied: dict = field(default_factory=dict)  # symbol -> rva
    edited: bool = False   # overlaps a post-link edit: compared with the bytes the linker wrote
    hints: dict = field(default_factory=dict); extra: dict = field(default_factory=dict); owned: dict = field(default_factory=dict)  # targets seen only in data; funclets and data verified (rva -> size)

    def scoped(self, y):
        """File-static symbols are private to their unit; the same name elsewhere is another object."""
        z = re.fullmatch(r'(_\w+)@\d+', y.name)                                      # __stdcall import: the import table has no @n
        if z and z[1] in known(self.module): return z[1]
        return f'{self.unit}|{y.name}' if y.cls == 3 and y.section > 0 and y.name not in known(self.module) else y.name


def functions(obj, module, unit=''):
    """One Fn per function symbol; a /Gy COMDAT is one function. Labels and jump tables stay inside the extent."""
    for s in obj.sections:
        if not s.name.startswith('.text'): continue
        heads = sorted((y for y in obj.symbols.values() if y.section == s.index and y.type == 0x20), key=lambda y: y.value)
        for i, y in enumerate(heads):
            end = heads[i + 1].value if i + 1 < len(heads) else len(s.data)
            rel = [(q.off - y.value, obj.symbols[q.sym], q.type) for q in s.relocs if y.value <= q.off < end]
            f = Fn(module, y.name, s.data[y.value:end], rel, unit); f.name = f.scoped(y); f.obj, f.sec, f.start = obj, s.index, y.value; yield f


ABS = {'__except_list': 0, '__fltused': 0x9875}


@functools.lru_cache(None)
def referers(key):
    """target rva -> relocation sites (DLLs keep .reloc, so this lists every absolute reference of the original)."""
    m = mod(key); d = defaultdict(list)
    for r in m.relocs: d[m.u32(r) - m.base].append(r)
    return d


def check(f, names, m, sec, lo, hi, rva, bad, seen, code):
    """Candidate section bytes [lo, hi) against the original at rva, following every relocation. code: the function body itself."""
    s = f.obj.sections[sec - 1]; o_ = f.obj
    data, rel = (f.data, f.relocs) if code else (s.data[lo:hi], [(q.off - lo, o_.symbols[q.sym], q.type) for q in s.relocs if lo <= q.off < hi])
    old, hit = compiled(f.module, rva, len(data)); f.edited |= hit
    a, b = bytearray(data), bytearray(old.ljust(len(data), b'\0')); sites = set()
    into = f.implied if code or s.name.startswith('.text') else f.hints
    for off, y, t in rel:
        add, = struct.unpack_from('<I', a, off); got, = struct.unpack_from('<I', b, off)
        if y.name in ABS:
            if got != (add + ABS[y.name]) & 0xffffffff: bad.append(f'+{off:#x} {y.name}: {got:#x}')
            a[off:off + 4] = b[off:off + 4] = b'\0' * 4; continue
        if t == DIR32: tgt = got - add - m.base; sites.add(rva + off)
        elif t == REL32: tgt = got + rva + off + 4 - add
        else: bad.append(f'reloc type {t}'); continue
        tgt &= 0xffffffff
        a[off:off + 4] = b[off:off + 4] = b'\0' * 4
        if y.section == f.sec and y.type != 0x20:                                  # label / jump table in this function
            if tgt != f.rva + y.value - f.start: bad.append(f'+{off:#x} {y.name}: local target {tgt:#x}')
        elif f.scoped(y) == f.name:
            if tgt != f.rva: bad.append(f'+{off:#x} self reference {tgt:#x}')
        elif PRIVATE.match(y.name) and y.section > 0:                               # funclets, FuncInfo, unwind maps, literals: verify the contents
            q = o_.sections[y.section - 1]; whole = q.name.startswith(('.text', '.xdata'))
            z = (y.section, 0 if whole else y.value)
            if whole: base, end = tgt - y.value, len(q.data)
            else: base, end = tgt, min([v.value for v in o_.symbols.values() if v.section == y.section and v.value > y.value] + [len(q.data)])
            if z in seen:
                if seen[z] != base: bad.append(f'+{off:#x} {y.name}: two addresses')
                continue
            seen[z] = base
            if q.chars & 0x80: into.setdefault(y.name, tgt); continue
            if m.section_of(base) not in (('.text',) if q.name.startswith('.text') else ('.rdata', '.data')): bad.append(f'+{off:#x} {y.name}: {base:#x} in {m.section_of(base)}'); continue
            n = len(bad); check(f, names, m, y.section, z[1], end, base, bad, seen, False)
            if len(bad) > n: bad.insert(n, f'+{off:#x} {y.name}: content differs at {base:#x}')
            if q.name.startswith('.text'): f.extra[base] = end
        else:
            n_ = f.scoped(y)
            if n_ in names:
                if names[n_][0] != tgt: bad.append(f'+{off:#x} {y.name}: target {tgt:#x} != {names[n_][0]:#x}'); continue
            elif into.setdefault(n_, tgt) != tgt: bad.append(f'+{off:#x} {y.name}: two addresses'); continue
            q = o_.sections[y.section - 1] if y.section > 0 else None
            if q is None or y.type == 0x20 or q.chars & 0x80 or (y.section, y.value) in seen: continue
            seen[(y.section, y.value)] = tgt                                        # data defined by the unit (vtables, tables, records): contents must agree
            end = min([v.value for v in o_.symbols.values() if v.section == y.section and v.value > y.value] + [len(q.data)])
            if m.section_of(tgt) not in ('.rdata', '.data'): bad.append(f'+{off:#x} {y.name}: data in {m.section_of(tgt)}'); continue
            k = len(bad); check(f, names, m, y.section, y.value, end, tgt, bad, seen, False)
            if len(bad) > k: bad.insert(k, f'+{off:#x} {y.name}: content differs at {tgt:#x}')
            else: f.owned[tgt] = end - y.value
    if m.relocs and sites != set(m.relocs_in(rva, rva + len(a))): bad.append(f'relocation sites differ at {rva:#x}')
    if a != b: bad.append(f'{sum(x != y for x, y in zip(a, b))} of {len(a)} bytes differ')
    if code: f.diff = (bytes(a), bytes(b))


def compare(f, names):
    if f.rva is None: f.state = 'UNPLACED'; return f
    f.implied, f.hints, f.extra, f.owned, f.edited, bad = {}, {}, {}, {}, False, []
    check(f, names, mod(f.module), f.sec, 0, 0, f.rva, bad, {}, True)
    f.state = 'MISMATCH' if bad else ('RELOC_NORMALIZED' if f.implied else 'STRICT')
    f.why = '; '.join(bad[-1:] + bad[:3]); return f


def sole_user(f, tgt):
    """Every absolute reference to tgt in the original comes from this function, so no other code can contradict the binding."""
    r = referers(f.module).get(tgt, []); own = [(f.rva, f.rva + len(f.data))] + [(a, a + n) for a, n in f.extra.items()]
    return bool(r) and mod(f.module).section_of(tgt) == '.data' and all(any(a <= x < b for a, b in own) for x in r)


@functools.lru_cache(None)
def jumps(key):
    """target -> starts of the census initialisers that are a single jmp or start with a call/jmp to it"""
    m = mod(key); d = defaultdict(list)
    for r, f in census()[key].items():
        if f['kind'] == 'static_init':
            b = m.read(r, f['size'])
            for i in range(0, f['size'] - 4):
                if b[i] in (0xE8, 0xE9): d[(r + i + 5 + struct.unpack_from('<i', b, i + 1)[0]) & 0xffffffff].append(r)
    return d


def place_init(f, names, guess):
    """Compiler-named initialisers (_$E1...) carry no name in the original: take the one census initialiser that references what this one references."""
    c = None; m = mod(f.module)
    for off, y, t in f.relocs:
        n = f.scoped(y); r = names[n][0] if n in names else guess.get(n)
        if t == REL32 and r is not None: c = (c if c is not None else set(jumps(f.module).get(r, []))) & set(jumps(f.module).get(r, []))
        if t != DIR32 or r is None or n.startswith('__imp_'): continue
        s = {x - off for x in referers(f.module).get((r + struct.unpack_from('<I', f.data, off)[0]) & 0xffffffff, [])}
        c = s if c is None else c & s
    if not c: return
    hit = []
    for r in c:
        if census()[f.module].get(r, {}).get('kind') in ('static_init', 'static_init_body', 'atexit_stub', 'function', 'empty'):
            f.rva = r
            if compare(f, names).state != 'MISMATCH': hit.append(r)
    f.rva, f.state = None, 'UNPLACED'
    if len(hit) == 1: f.rva = hit[0]; compare(f, names)


def extent_ok(f):
    """The oracle's own function boundary (census) must equal the candidate's, so a prefix or an over-long extent cannot pass."""
    e = extents(f.module).get(f.rva)
    if e is None: return False if extents(f.module) else None
    pad = len(f.data) - e
    return 0 <= pad < 16 and set(f.data[e:]) <= {0x90, 0xCC}


@functools.lru_cache(None)
def census():
    p = ROOT / 'db/functions.json'; d = defaultdict(dict)
    if p.exists():
        for f in json.loads(p.read_text(encoding='utf-8'))['functions']: d[f['m']][int(f['rva'], 16)] = f
    return d


def extents(key, first_party=False):
    """rva -> size without filler (tools/census.py, which never sees a candidate)."""
    return {r: f['size'] for r, f in census()[key].items() if not (first_party and f.get('lib'))}


def settle(fns, exclude=()):
    """Compare everything and close proofs over the whole build. Mutates fns."""
    per = defaultdict(list)
    for f in fns: per[f.module].append(f)
    for key, fs in per.items():
        names = {n: v for n, v in known(key).items() if n not in exclude}
        for f in fs:
            f.rva = names[f.name][0] if f.name in names else None
            compare(f, names)
        pending = [f for f in fs if f.state == 'UNPLACED']                         # place helpers through matching callers
        for _ in range(8):
            guess = {n: r for f in fs if f.state in ('STRICT', 'RELOC_NORMALIZED') for n, r in {**f.hints, **f.implied}.items()}
            guess.update({f.name: f.rva for f in fs if f.state in ('STRICT', 'RELOC_NORMALIZED') and '|_$E' in f.name})   # bodies already placed by their references
            for f in pending:
                if f.rva is None and '|_$E' in f.name and f.name not in guess: place_init(f, names, guess)
            new = [f for f in pending if f.rva is None and f.name in guess]
            for f in new: f.rva = guess[f.name]; compare(f, names)
            if not new and not any(f.rva is not None and not f.__dict__.get('seen_') and not f.__dict__.__setitem__('seen_', 1) for f in pending): break
        for f in fs:
            if f.state in ('STRICT', 'RELOC_NORMALIZED') and extent_ok(f) is False: f.state, f.why = 'MISMATCH', 'extent differs from the census'
        use = defaultdict(lambda: defaultdict(set)); own = {}
        for f in fs:
            if f.state in ('STRICT', 'RELOC_NORMALIZED'):
                own[f.name] = f.rva
                for n, r in {**f.hints, **f.implied}.items(): use[n][r].add(f.name)
        rev = defaultdict(set)
        for n, d in use.items():
            for r in d: rev[r].add(n)
        for n, v in names.items(): rev[v[0]].add(n)
        ok = set()
        for n, d in use.items():
            r = next(iter(d))
            data = mod(key).section_of(r) != '.text'
            if len(d) == 1 and (own.get(n) == r or data and len(d[r]) >= 2 and rev[r] == {n}): ok.add(n)
        alive = {f.name for f in fs if f.state in ('STRICT', 'RELOC_NORMALIZED')}
        for f in fs:
            clash = [n for n in {**f.hints, **f.implied} if f.state != 'MISMATCH' and len(use[n]) > 1]
            if clash: f.state, f.why = 'MISMATCH', f'{clash[0]}: other functions use another address'
            elif f.state == 'RELOC_NORMALIZED':
                open_ = [n for n, r in f.implied.items() if n not in ok and not (rev[r] == {n} and (sole_user(f, r) or '|' in n and r in f.owned))]   # file-private data: contents verified and nobody else claims the address
                if open_: f.why = 'unproven: ' + ', '.join(f'{n}@{f.implied[n]:#x}' for n in open_)
                else: f.state = 'STRICT'
    return fns


def show(f):
    from odis import MD
    import difflib
    (a, b) = f.diff; m = mod(f.module); rel = {o: y.name for o, y, _ in f.relocs}
    def lines(d, r=None):
        out = []
        for i in MD.disasm(d, 0):
            n = [rel[o] for o in range(i.address, i.address + i.size) if o in rel] if r else []
            t = re.sub(r'0x[0-9a-f]+', lambda x: x[0], i.op_str)
            out.append((f'{i.mnemonic} {t}', f"{i.address:04x} {i.mnemonic} {i.op_str}{'  ; ' + n[0] if n else ''}"))
        return out
    A, B = lines(b), lines(a, True)
    for tag, i, j, k, l in difflib.SequenceMatcher(None, [x[0] for x in A], [x[0] for x in B], False).get_opcodes():
        for q in range(max(j - i, l - k)):
            x = A[i + q][1] if i + q < j else ''; y = B[k + q][1] if k + q < l else ''
            print(f"  {x:<52.52}{' ' if tag == 'equal' else '|'} {y}")


def main(a):
    key, src = a[0], Path(a[1]); prof = a[a.index('--profile') + 1] if '--profile' in a else ('exe' if key == 'prism3d' else 'dll')
    fl = PROFILES[prof] + [x for x in a[2:] if x[:1] == '-' and len(x) > 2 and x[1] != '-']
    try: o = Obj(cc.build(src, fl))
    except cc.CompileError as e: raise SystemExit(str(e))
    fs = settle(list(functions(o, key))); sub = a[a.index('-f') + 1] if '-f' in a else ''
    for f in fs:
        if sub in f.name and (f.state != 'UNPLACED' or sub):
            print(f"{f.state:<17}{f.rva if f.rva is None else hex(f.rva)} {len(f.data):5} {f.name}  {f.why}")
            if '-v' in a and f.state == 'MISMATCH': show(f)


if __name__ == '__main__': main(sys.argv[1:])
