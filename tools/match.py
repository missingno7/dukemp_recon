"""Strict function comparator: compiled COFF object vs oracle module.

  python -I tools/match.py MODULE FILE.cpp [-f NAME-SUBSTRING] [-v] [--profile P]     try a candidate (diagnostic, fresh compile)

A function is identified by its decorated name: export, pmd debug symbol, or config/symbols.json. States:
  STRICT            every byte of the COMDAT (own padding included) equal, relocation sites equal, every target proven
  RELOC_NORMALIZED  bytes equal, but the listed targets have no independent proof yet
  MISMATCH / UNPLACED
Proven target: import slot or export of that exact name; debug symbol; registered binding (config/symbols*.json with evidence);
literal or float constant whose content equals the oracle; a function that is itself STRICT at that address (greatest fixed point over the build);
a data symbol whose complete contents are defined by the build and equal; an all-zero data symbol that two different original functions, or its only user, give
one address. One address per symbol and one symbol per address. Targets seen only inside data (vtable slots, record members) need the same proof.
Fn.self lists targets whose identity rests only on our own source being consistent; verify.py reports those functions separately.
"""
import bisect, functools, json, re, struct, sys
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import compiled, mod, ROOT
from coff import Obj
import cc

PROFILES = {'dll': ['-O2', '-G6', '-MD', '-W3'], 'exe': ['-O2', '-G6', '-Op', '-MT', '-W3'],
            'granny': ['@sp5', '-O2', '-Ob1', '-Ow', '-G6', '-GX', '-GR', '-ML', '-W3'], 'bink': ['@sp4', '-O2', '-G6', '-W3']}      # granny.dll: docs/granny.md; the first word names the compiler (tools/cc.py TREES)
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
        if n: d[n if n[0] == '?' or re.fullmatch(r'_\w+@\d+', n) else '_' + n] = (r, 'export')   # __declspec(dllexport) __stdcall keeps the decorated name in the export table (granny.dll)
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


@functools.lru_cache(None)
def starts(key):
    """sorted addresses at which something begins in the original: every referenced address, every binary or registered name"""
    c = {r for r, _ in known(key).values()} | set(referers(key))
    for f in census()[key].values(): c.update(int(x, 16) for k in ('globals', 'strings') for x in f.get(k, []))   # the EXE has no .reloc
    return sorted(c)


def following(key, r):
    """distance from r to the next address at which something begins"""
    a = starts(key); i = bisect.bisect_right(a, r); return (a[i] if i < len(a) else mod(key).size) - r


@functools.lru_cache(None)
def named(key):
    """addresses of binary names and registered bindings, sorted"""
    return sorted({r for r, _ in known(key).values()})


def located(key, r, evidence):
    """A hand-written binding must cite an address from which the original really refers to r (in the cited function, table or at the cited site)."""
    if evidence.startswith('binding: ') is False or evidence[9:].startswith(('GetProcAddress', 'record name string', 'import table')): return True
    sites = referers(key).get(r, []); calls = callers(key).get(r, ())
    for x in re.findall(r'0x([0-9a-f]+)', evidence):
        x = int(x, 16); n = extents(key).get(x, 0x200)
        if x in calls or any(x <= z < x + n for z in sites): return True
    return False


@functools.lru_cache(None)
def callers(key):
    d = defaultdict(set)
    for r, f in census()[key].items():
        for c in f.get('callees', []): d[int(c, 16)].add(r)
    return d


@functools.lru_cache(None)
def bodies(key):
    c = defaultdict(int)
    for f in census()[key].values(): c[f.get('fh')] += 1
    return c


@dataclass
class Fn:
    module: str; name: str; data: bytes; relocs: list; unit: str = ''
    rva: int = None; state: str = 'UNPLACED'; why: str = ''; implied: dict = field(default_factory=dict)  # symbol -> rva
    edited: bool = False   # overlaps a post-link edit: compared with the bytes the linker wrote
    hints: dict = field(default_factory=dict); extra: dict = field(default_factory=dict); owned: dict = field(default_factory=dict); defined: set = field(default_factory=set); self: list = field(default_factory=list); tails: set = field(default_factory=set); folded: list = field(default_factory=list)  # targets seen only in data; funclets and data verified (rva -> size)

    def scoped(self, y):
        """File-static symbols are private to their unit; the same name elsewhere is another object."""
        if y.cls == 105 and y.section == 0 and len(y.aux) >= 4 and y.name not in known(self.module):   # weak external (??_E, the vector deleting destructor): the linker takes its default, ??_G
            y = self.obj.symbols[struct.unpack_from('<I', y.aux)[0]]
        z = re.fullmatch(r'(_\w+)@\d+', y.name)                                      # __stdcall import: the import table has no @n
        if z and z[1] in known(self.module) and known(self.module)[z[1]][1] in ('import', 'import thunk'): return z[1]
        return f'{self.unit}|{y.name}' if y.cls == 3 and y.section > 0 and y.name not in known(self.module) else y.name


def functions(obj, module, unit=''):
    """One Fn per function symbol; a /Gy COMDAT is one function. Labels and jump tables stay inside the extent."""
    for s in obj.sections:
        if not s.name.startswith('.text'): continue
        heads = sorted((y for y in obj.symbols.values() if y.section == s.index and y.type == 0x20), key=lambda y: y.value)
        for i, y in enumerate(heads):
            end = heads[i + 1].value if i + 1 < len(heads) else getattr(obj, 'code_end', len(s.data))      # code_end: tools/masm.py, which compares the text behind the code itself
            rel = [(q.off - y.value, obj.symbols[q.sym], q.type) for q in s.relocs if y.value <= q.off < end]
            f = Fn(module, y.name, s.data[y.value:end], rel, unit); f.name = f.scoped(y); f.obj, f.sec, f.start = obj, s.index, y.value; yield f


ABS = {'__except_list': 0, '__fltused': 0x9875}


@functools.lru_cache(None)
def referers(key):
    """target rva -> relocation sites (DLLs keep .reloc, so this lists every absolute reference of the original).
    The EXE has no .reloc: the aligned words of its data sections that hold the start of a function (358 of 65,930; only 36 others point into .text)."""
    m = mod(key); d = defaultdict(list)
    for r in m.relocs: d[m.u32(r) - m.base].append(r)
    if not m.relocs:
        e = extents(key)
        for n, (va, vs, rs) in m.sections.items():
            if n in ('.rdata', '.data'):
                for a in range(va, va + min(vs, rs) - 3, 4):
                    if m.u32(a) - m.base in e: d[m.u32(a) - m.base].append(a)
    return d


def rtti_in_front(m, a):
    """does the word in front of the vtable at a point to a complete object locator (signature 0, type descriptor with a class name)?"""
    def ptr(x): r = m.u32(x) - m.base; return r if x in m.relocs_in(x, x + 1) and 0 < r < m.size else 0
    c = ptr(a - 4); t = c and m.u32(c) == 0 and ptr(c + 12); return bool(t) and m.read(t + 8, 3) == b'.?A'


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
        if t == DIR32 and not m.section_of(tgt): bad.append(f'+{off:#x} {y.name}: {tgt:#x} is outside the program (a plain number in the original?)')
        a[off:off + 4] = b[off:off + 4] = b'\0' * 4
        if y.section == f.sec and y.type != 0x20:                                  # label / jump table in this function
            if tgt != f.rva + y.value - f.start: bad.append(f'+{off:#x} {y.name}: local target {tgt:#x}')
        elif y.name.startswith('__real@') and m.section_of(tgt) != '.rdata': bad.append(f'+{off:#x} {y.name}: constant in {m.section_of(tgt)}')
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
            if q.chars & 0x80:
                n_ = y.name if y.name.startswith('??_C@') else f'{f.unit}|{y.name}'
                if any(m.read(tgt, end - y.value)): bad.append(f'+{off:#x} {y.name}: the original has contents at {tgt:#x}')
                elif into.setdefault(n_, tgt) != tgt: bad.append(f'+{off:#x} {y.name}: two addresses')
                else: f.defined.add(n_)
                continue
            if m.section_of(base) not in (('.text',) if q.name.startswith('.text') else ('.rdata', '.data')): bad.append(f'+{off:#x} {y.name}: {base:#x} in {m.section_of(base)}'); continue
            n = len(bad); check(f, names, m, y.section, z[1], end, base, bad, seen, False)
            if len(bad) > n: bad.insert(n, f'+{off:#x} {y.name}: content differs at {base:#x}')
            if q.name.startswith('.text'): f.extra[base] = end
        else:
            n_ = f.scoped(y)
            if n_ in names:
                if names[n_][0] != tgt: bad.append(f'+{off:#x} {y.name}: target {tgt:#x} != {names[n_][0]:#x}'); continue
                if 0 < add < 0x80000000:                                            # name + offset must stay inside the named object (its end address is allowed)
                    k = bisect.bisect_right(named(f.module), tgt); k = named(f.module)[k] if k < len(named(f.module)) else 1 << 32
                    if k < tgt + add and not (code and tgt + add - k < 16 and compared(f, off)) or k == tgt + add and code and memory(f, off): bad.append(f'+{off:#x} {y.name}+{add:#x}: reaches the known symbol at {k:#x}'); continue
            elif into.setdefault(n_, tgt) != tgt: bad.append(f'+{off:#x} {y.name}: two addresses'); continue
            q = o_.sections[y.section - 1] if y.section > 0 else None
            if q is None and y.section == 0 and y.value and any(m.read(tgt, y.value)): bad.append(f'+{off:#x} {y.name}: the original has contents at {tgt:#x}')
            if q is not None and q.chars & 0x80 and y.type != 0x20:                     # zero-initialised by the unit: the original must be zero over the whole object
                end = min([v.value for v in o_.symbols.values() if v.section == y.section and v.value > y.value] + [q.size if hasattr(q, 'size') else len(q.data)])
                if any(m.read(tgt, end - y.value)): bad.append(f'+{off:#x} {y.name}: the original has contents at {tgt:#x}')
                else: f.defined.add(n_)
            if q is None or y.type == 0x20 or q.chars & 0x80 or (y.section, y.value) in seen: continue
            seen[(y.section, y.value)] = tgt                                        # data defined by the unit (vtables, tables, records): contents must agree
            end = min([v.value for v in o_.symbols.values() if v.section == y.section and v.value > y.value] + [len(q.data)])
            if m.section_of(tgt) not in ('.rdata', '.data'): bad.append(f'+{off:#x} {y.name}: data in {m.section_of(tgt)}'); continue
            nx = following(f.module, tgt); cut = y.value + nx                          # our own filler before an 8-aligned neighbour is not part of the object
            if cut < end < cut + 8 and end % 8 == 0 and not any(q.data[cut:end]) and not any(cut <= z.off < end for z in q.relocs): end = cut
            k = len(bad); front = y.value if y.value == 4 and y.name.startswith('??_7') and not any(v.value < 4 and not v.name.startswith('.') for v in o_.symbols.values() if v.section == y.section) else 0   # /GR: the word in front of slot 0 points to the RTTI records
            check(f, names, m, y.section, y.value - front, end, tgt - front, bad, seen, False)
            if y.name.startswith('??_7') and not front and rtti_in_front(m, tgt): bad.append(f'+{off:#x} {y.name}: the original has RTTI records in front of {tgt:#x}, ours has none')
            if len(bad) > k: bad.insert(k, f'+{off:#x} {y.name}: content differs at {tgt:#x}')
            else:
                f.owned[tgt] = n = end - y.value; f.defined.add(n_); gap = following(f.module, tgt + n - 1) - 1
                if gap >= 4 and gap < 8 and (tgt + n + gap) % 8 == 0 and not any(m.read(tgt + n, gap)): f.tails.add(n_)   # filler before an 8-aligned object, or a lost zero: undecidable, reported
                elif n <= 4 and gap % 4 == 0 and tgt % 4 == 0: f.tails.add(n_)   # a single word before data that nothing refers to: undecidable, reported
                elif gap >= 4 and filled(f, names, m, tgt + n, gap, y, end, seen): f.tails.add(n_)   # the unit itself defines what stands there; reported
                elif gap >= 4 or any(m.read(tgt + n, gap)): bad.append(f'+{off:#x} {y.name}: ends {gap} bytes before the next object at {tgt + n + gap:#x}')
    if m.relocs and sites != set(m.relocs_in(rva, rva + len(a))): bad.append(f'relocation sites differ at {rva:#x}')
    if not m.relocs and (code or s.name.startswith('.text')):                          # the EXE has no .reloc: no literal address may stand for an object
        for off, v in literals(bytes(data)):
            if rva + off not in sites and m.section_of(v - m.base) and (v & 0xffff or v - m.base in starts(f.module)): bad.append(f'+{off:#x}: literal address {v:#x}')
    if a != b: bad.append(f'{sum(x != y for x, y in zip(a, b))} of {len(a)} bytes differ')
    if code: f.diff = (bytes(a), bytes(b))


def filled(f, names, m, a, size, y0, end, seen, whole=False):
    """Data behind an object that nothing in the original refers to: accepted only if the data that follows the object in the compiled unit (or, when the object closes
    its section, the start of another data section of the unit) has the same contents over the whole gap; at most 7 bytes of zeros may be missing at the end."""
    o_ = f.obj; here = o_.sections[y0.section - 1]
    if not any(m.read(a, size)): return False
    if size == 4 and m.u32(a) - m.base in range(m.size) and a in m.relocs_in(a, a + 1):   # the word in front of the next vtable (/GR): that vtable must be the unit's own and bound by name to a + 4
        for i, q in enumerate(o_.sections, 1):
            v = next((v for v in o_.symbols.values() if v.section == i and v.value == 4 and v.name.startswith('??_7')), None) if q.chars & 0x1000 and i != y0.section else None
            if v and names.get(v.name, (0,))[0] == a + 4:
                bad = []; h = dict(f.hints); check(f, names, m, i, 0, 4, a, bad, dict(seen), False)
                if not bad: return True
                f.hints.clear(); f.hints.update(h)
    w = a + size - 4                                                                # both, one behind the other: the unit's own data up to the RTTI word of its own vtable. Each part is compared as if it stood alone; the word begins another section, so the data must end there (whole)
    if size > 4 and w % 4 == 0 and m.u32(w) - m.base in range(m.size) and w in m.relocs_in(w, w + 1):
        h = dict(f.hints)
        if filled(f, names, m, w, 4, y0, end, seen) and filled(f, names, m, a, size - 4, y0, end, seen, True): return True
        f.hints.clear(); f.hints.update(h)
    runs = [(y0.section, end)] if end < len(here.data) else [(i, 0) for i, q in enumerate(o_.sections, 1) if i != y0.section and q.name.startswith(('.rdata', '.data')) and not q.chars & 0x80]
    for i, lo in runs:
        q = o_.sections[i - 1]; hi = min(lo + size, len(q.data)); at = {v.value: v for v in o_.symbols.values() if v.section == i and v.type != 0x20 and not v.name.startswith('.')}
        if lo not in at or hi != len(q.data) and (whole or hi not in at) or lo + size - hi > 7 or any(m.read(a + hi - lo, lo + size - hi)) or not any(q.data[lo:hi]) and not any(lo <= z.off < hi for z in q.relocs): continue
        if any(lo <= v < hi and (n := f.scoped(y)) in names and names[n][0] != a + v - lo for v, y in at.items()): continue
        bad = []; h = dict(f.hints); check(f, names, m, i, lo, hi, a, bad, dict(seen), False)
        if not bad: return True
        f.hints.clear(); f.hints.update(h)
    return not whole and any(o is not o_ and opens(o, m, a, size, names) for o in PEERS.get(f.module, ()))


PEERS = {}                                                                          # module -> objects of the build (settle)
def opens(o, m, a, size, names):
    """Does the gap hold the data that opens the read-only data of another unit of the build? Its own .rdata section must be the whole gap (at most zeros up to the 8-aligned
    end missing), and the first COMDAT .rdata behind it in that object must have a name bound independently to the address at which the gap ends."""
    for i, q in enumerate(o.sections):
        if q.name != '.rdata' or q.chars & 0x1080 or q.relocs or not any(q.data) or not len(q.data) <= size < len(q.data) + 8 or m.read(a, size) != q.data.ljust(size, b'\0'): continue
        z = next((k for k, x in enumerate(o.sections[i + 1:], i + 2) if x.chars & 0x1000 and x.name == '.rdata'), None)
        if z and any(y.section == z and y.value == 0 and not y.name.startswith('.') and names.get(y.name, (0,))[0] == a + size for y in o.symbols.values()): return True
    return False


def operands(data):
    from odis import MD
    for i in MD.disasm(data, 0): yield i, i.encoding


def literals(data):
    """(offset, value) of every 32-bit displacement and immediate"""
    for i, e in operands(data):
        for o, n in ((e.disp_offset, e.disp_size), (e.imm_offset, e.imm_size)):
            if o and n == 4 and i.mnemonic[0] != 'j' and i.mnemonic != 'call': yield i.address + o, struct.unpack_from('<I', data, i.address + o)[0]


def memory(f, off):
    """does the field at off belong to a memory operand (an access) and not to an immediate (an address)?"""
    return any(i.address + e.disp_offset == off and e.disp_size == 4 for i, e in operands(bytes(f.data)) if i.address <= off < i.address + i.size)


def compared(f, off):
    """is the field at off the immediate of a cmp? (end bound of a loop whose pointer is biased by a member offset: never dereferenced)"""
    return any(i.mnemonic == 'cmp' and i.address + e.imm_offset == off and e.imm_size == 4 for i, e in operands(bytes(f.data)) if i.address <= off < i.address + i.size)


def compare(f, names):
    if f.rva is None: f.state = 'UNPLACED'; return f
    f.implied, f.hints, f.extra, f.owned, f.edited, f.defined, f.tails, bad = {}, {}, {}, {}, False, set(), set(), []
    check(f, names, mod(f.module), f.sec, 0, 0, f.rva, bad, {}, True)
    f.state = 'MISMATCH' if bad else ('RELOC_NORMALIZED' if f.implied or f.hints else 'STRICT')
    f.why = '; '.join(bad[-1:] + bad[:3]); return f


def sole_user(f, tgt):
    """Every absolute reference to tgt in the original comes from this function, so no other code can contradict the binding."""
    r = referers(f.module).get(tgt, []); own = [(f.rva, f.rva + len(f.data))] + [(a, a + n) for a, n in f.extra.items()]
    return bool(r) and mod(f.module).section_of(tgt) == '.data' and all(any(a <= x < b for a, b in own) for x in r)


@functools.lru_cache(None)
def jumps(key):
    """target -> starts of the census initialisers and atexit stubs that call or jump to it"""
    m = mod(key); d = defaultdict(list)
    for r, f in census()[key].items():
        if f['kind'] in ('static_init', 'static_init_body', 'atexit_stub'):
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


def place_by_unit(fs, names):
    """Initialisers of file-static constants from a header (granny: the same 6 or 15 in 73 files) refer to nothing that has a name. The compiler puts all of a unit's initialisers in front
    of its first function and LINK keeps the order: the k initialisers of the unit are the last k census initialisers in front of the unit's first placed function. Only a position: every byte
    and every target is compared afterwards as for any other function."""
    unit = defaultdict(list); claims = defaultdict(set); c = sorted(census()[fs[0].module])
    for f in fs: unit[f.unit].append(f); f.rva is not None and claims[f.rva].add(f.name)
    for q in unit.values():
        e = [f for f in q if '|_$E' in f.name]
        if not e or any(f.rva is not None for f in e): continue
        for f in q:                                                                   # in the order of the source; not a function that identical code folding moved to another unit
            if f in e or f.rva is None or f.state not in ('STRICT', 'RELOC_NORMALIZED') or len(claims[f.rva]) > 1: continue
            i = bisect.bisect_left(c, f.rva); run = []
            while i and any(x.rva == c[i - 1] for x in q): i -= 1                      # functions of the unit in front that another unit shares
            while i and census()[f.module][c[i - 1]]['kind'] in ('static_init', 'static_init_body', 'atexit_stub'): i -= 1; run.insert(0, c[i])
            if len(run) >= len(e):
                for x, r in zip(e, run[-len(e):]): x.rva = r; compare(x, names)
                if not any(x.state == 'MISMATCH' for x in e): break                   # all of them or none: f may be a function that LINK folded into a unit we do not have yet
                for x in e: x.rva = None; compare(x, names)


def extent_ok(f):
    """The oracle's own function boundary (census) must equal the candidate's, so a prefix or an over-long extent cannot pass."""
    e = extents(f.module).get(f.rva)
    if e is None: return False                                                          # also when db/functions.json is missing: no extent, no proof
    pad = len(f.data) - e
    return 0 <= pad < 16 and set(f.data[e:]) <= {0x90, 0xCC}


@functools.lru_cache(None)
def census():
    p = ROOT / 'db/functions.json'; d = defaultdict(dict)
    if p.exists():
        for f in json.loads(p.read_text(encoding='utf-8'))['functions']: d[f['m']][int(f['rva'], 16)] = f
    return d


@functools.lru_cache(None)
def extents(key, first_party=False):
    """rva -> size without filler (tools/census.py, which never sees a candidate)."""
    return {r: f['size'] for r, f in census()[key].items() if not (first_party and f.get('lib'))}


def initialised(key, r):
    """has the original object at r contents (anything but zeros before the next object)?"""
    return any(mod(key).read(r, min(following(key, r), 0x1000)))


def close(key, fs, names):
    """Greatest fixed point: start from every byte-equal function, drop those with an unproven target until nothing changes."""
    fs = [f for f in fs if f.state != 'UNPLACED']; m = mod(key)
    use = defaultdict(lambda: defaultdict(set)); alive = {id(f): f for f in fs if f.state in ('STRICT', 'RELOC_NORMALIZED')}
    for f in alive.values():
        for n, r in {**f.hints, **f.implied}.items(): use[n][r].add(f.rva)
    for f in fs:
        clash = [n for n in {**f.hints, **f.implied} if f.state != 'MISMATCH' and len(use[n]) > 1]
        if clash: f.state, f.why = 'MISMATCH', f'{clash[0]}: other functions use another address'; alive.pop(id(f), None)
    rev = defaultdict(set)
    for n, d in use.items():
        for r in d: rev[r].add(n)
    for n, v in names.items(): rev[v[0]].add(n)
    binary = defaultdict(set)
    for n, v in names.items(): v[1].startswith('binding') or binary[v[0]].add(n)
    for f in alive.values(): f.folded = sorted({f.scoped(y) for _, y, _ in f.relocs if f.scoped(y) in names and len(binary[names[f.scoped(y)][0]]) > 1})   # identical code under several names: the bytes cannot tell which
    while True:
        own, users, full = defaultdict(set), defaultdict(set), set()
        for f in alive.values():
            own[f.name].add(f.rva); full |= {(n, {**f.hints, **f.implied}.get(n)) for n in f.defined}
            for n, r in {**f.hints, **f.implied}.items(): users[n, r].add(f.rva)
        def proof(f, n, r):
            if m.section_of(r) == '.text': return 'callee' if r in own[n] and not binary.get(r) else None    # an address the original names is not some other function
            if not m.section_of(r) or rev[r] != {n}: return None
            if initialised(key, r): return 'contents' if (n, r) in full else None
            return 'users' if len(users[n, r]) > 1 else 'sole user' if sole_user(f, r) or '|' in n and (n, r) in full else None
        drop = []
        for f in alive.values():
            p = {n: proof(f, n, r) for n, r in {**f.hints, **f.implied}.items()}; open_ = [n for n in p if not p[n]]
            f.self = sorted(n for n in p if p[n] in ('callee', 'users', 'sole user') and '|_$E' not in n) + sorted(f.tails) + sorted({z for _, y, _ in f.relocs if (z := f.scoped(y)) in names and 'inferred' in names[z][1]})
            if open_: drop.append(f); f.state = 'RELOC_NORMALIZED'; f.why = 'unproven: ' + ', '.join(f'{n}@{ {**f.hints, **f.implied}[n]:#x}' for n in open_)
        for f in drop: del alive[id(f)]
        if not drop: break
    for f in alive.values(): f.state = 'STRICT'


def settle(fns, exclude=()):
    """Compare everything and close proofs over the whole build. Mutates fns."""
    per = defaultdict(list)
    for f in fns: per[f.module].append(f)
    PEERS.clear(); PEERS.update({k: list({id(f.obj): f.obj for f in fs}.values()) for k, fs in per.items()})
    for key, fs in per.items():
        names = {n: v for n, v in known(key).items() if n not in exclude}
        for f in fs:
            f.rva = names[f.name][0] if f.name in names else None
            compare(f, names)
        if key == 'granny': place_by_unit(fs, names)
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
        for f in fs:
            if f.state in ('STRICT', 'RELOC_NORMALIZED') and len(f.data) <= 16 and not f.relocs and not located(key, f.rva, names.get(f.name, (0, ''))[1]):
                f.state, f.why = 'MISMATCH', 'a tiny body without references does not identify a function, and the binding cites no reference to it'
        close(key, fs, names)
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
