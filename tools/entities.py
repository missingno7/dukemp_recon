"""Class registry, constructor chains and virtual tables recovered from the pinned binaries.

  python -I tools/entities.py               -> db/classes.json, db/vtables.json (one record per line) for the target build
  python -I tools/entities.py --build cd    -> the same for a reference build, summary only

Method. The modules are laid out in a CPU emulator (unicorn) at private bases with their relocations applied and imports
bound to each other; CRT/kernel/engine-interface imports are python stubs, so no original program is ever run natively.
1. static initialisers (_initterm table) are called one by one; every .data write is attributed to its initialiser;
2. DLL_register is called; the engine functions it obtains with GetProcAddress are logging stubs, so every registration
   (script_register, cmd_register_command, cvar_register_variable, mm_register_loader ...) is captured with arguments;
3. each registered factory is called; vptr stores into the new object give the class chain base-first;
4. every function that stores a vptr is also called with a scratch `this`, which gives chains for unregistered classes.
"""
import bisect, collections, json, re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import pelib
from pelib import ROOT, FIRST_PARTY
BUILD = sys.argv[sys.argv.index('--build') + 1] if '--build' in sys.argv else 'gog'   # reference builds: report only, db/ is always the target
mod = lambda k: pelib.mod(k, BUILD)
from unicorn import *
from unicorn.x86_const import *
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
cs = Cs(CS_ARCH_X86, CS_MODE_32)
HEAP, STACK, STUB, TIB, END = 0x50000000, 0x60000000, 0x70000000, 0x7F000000, 0x70FFFFF0
BASES = {'duke_base': 0x10000000, 'p3shared': 0x20000000, 'pmd': 0x30000000, 'prism3d': 0x400000}
ORPHAN = 0x34000000   # base for any other module under test
h = lambda v: None if v is None else hex(v)


# ---------------------------------------------------------------- static part
def is_ptr_cell(m, rva, rel):
    v = m.u32(rva) - m.base
    return m.in_text(v) and (rva in rel if rel is not None else True)


def func_starts(m, _c={}):
    """Call targets, text addresses taken as data/immediates, exports. Approximate function starts, enough for attribution."""
    if m.key in _c: return _c[m.key]
    a, b = m.text; t = m.read(a, b - a); s = {r for _, r, n in m.exports if m.in_text(r)} | {m.entry}
    for x in re.finditer(rb'\xe8', t):
        if x.start() + 5 <= len(t):
            v = a + x.start() + 5 + struct.unpack_from('<i', t, x.start() + 1)[0]
            if m.in_text(v) and v % 16 == 0: s.add(v)
    for r in m.relocs:
        v = m.u32(r) - m.base
        if m.in_text(v) and v % 16 == 0: s.add(v)
    # functions nobody calls directly: aligned address after ret/jmp/padding in a linear sweep from the previous certain start
    seed = sorted(s) + [b]
    for p, q in zip(seed, seed[1:]):
        prev = ''
        for ad, sz, mn, op in cs.disasm_lite(t[p - a:q - a], p):
            if ad % 16 == 0 and prev in ('ret', 'jmp', 'int3', 'nop') and mn not in ('nop', 'int3') and t[ad - a - 1] in (0x90, 0xCC, 0xC3) + tuple(range(256)) * (prev in ('ret', 'jmp')): s.add(ad)
            prev = mn
    _c[m.key] = sorted(s); return _c[m.key]


def func_of(m, rva):
    s = func_starts(m); i = bisect.bisect_right(s, rva) - 1
    return s[i] if i >= 0 else None


VSTORE = re.compile(rb'(?:\xc7[\x00-\x03\x06\x07]|\xc7[\x40-\x43\x45-\x47].|\xc7[\x80-\x83\x85-\x87]....|\xc7\x04\x24|\xc7\x44\x24.|\xc7\x84\x24....)$', re.S)


def vtables(m, use_relocs=True, _c={}):
    """{rva: dict(n=slots, stores=[rva of the storing instruction's immediate])}: tables of code pointers in .rdata whose
    address is written to memory as an immediate (`mov [reg+d], imm32`)."""
    k = (m.key, use_relocs)
    if k in _c: return _c[k]
    rel = set(m.relocs) if use_relocs and m.relocs else None
    a, b = m.text; t = m.read(a, b - a); ra, rs, _ = m.sections['.rdata']
    cells = [r - a for r in m.relocs_in(a, b)] if rel is not None else \
        [x.start() + i for i in range(1) for x in re.finditer(rb'(?=[\x00-\xff]{4})', t, re.S)
         if ra <= struct.unpack_from('<I', t, x.start())[0] - m.base < ra + rs]
    st = collections.defaultdict(list); other = collections.defaultdict(list)
    for o in cells:
        v = struct.unpack_from('<I', t, o)[0] - m.base
        if not (ra <= v < ra + rs and v % 4 == 0 and is_ptr_cell(m, v, rel)): continue
        (st if VSTORE.search(t[max(0, o - 7):o]) else other)[v].append(a + o)
    starts = sorted(set(st) | set(other)); out = {}
    for i, v in enumerate(starts):
        if v not in st: continue
        e = starts[i + 1] if i + 1 < len(starts) else ra + rs; p = v
        while p < e and is_ptr_cell(m, p, rel): p += 4
        out[v] = dict(n=(p - v) // 4, stores=st[v])
    _c[k] = out; return out


def resolve(m, rva):
    """Slot target -> (kind, name): follows `jmp [IAT]` thunks."""
    c = m.read(rva, 6)
    if c[:2] == b'\xff\x25':
        i = m.imports.get(struct.unpack_from('<I', c, 2)[0] - m.base)
        if i: return i
    return None


def exports_at(m, _c={}):
    if m.key not in _c:
        d = collections.defaultdict(list)
        for _, r, n in m.exports:
            if n: d[r].append(n)
        _c[m.key] = d
    return _c[m.key]


# ---------------------------------------------------------------- emulator
class Emu:
    def __init__(self, keys=('p3shared', 'pmd', 'duke_base')):
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.mods = [mod(k) for k in keys]; self.base = {k: BASES.get(k, ORPHAN) for k in keys}
        self.stub = {}; self.names = {}; self.calls = []; self.writes = None; self.trace = None; self.notes = collections.Counter()
        uc.mem_map(HEAP, 0x4000000); uc.mem_map(STACK, 0x200000); uc.mem_map(STUB, 0x1000000); uc.mem_map(TIB, 0x1000)
        self.heap = HEAP + 0x1000; self.blocks = {}; self.obj0 = None
        for m in self.mods:
            b = self.base[m.key]; img = bytearray(m.img); d = b - m.base
            for r in m.relocs: struct.pack_into('<I', img, r, (struct.unpack_from('<I', img, r)[0] + d) & 0xFFFFFFFF)
            uc.mem_map(b, (m.size + 0xFFFF) & ~0xFFFF); uc.mem_write(b, bytes(img))
        exp = {m.path.name.lower(): (self.base[m.key], {n: r for _, r, n in m.exports}) for m in self.mods}
        for m in self.mods:
            for iat, (dll, n) in m.imports.items():
                e = exp.get(dll)
                self.w32(self.base[m.key] + iat, e[0] + e[1][n] if e and n in e[1] else self.stubaddr(n))
        uc.mem_write(TIB, struct.pack('<IIII', 0xFFFFFFFF, STACK + 0x200000, STACK, 0) + b'\0' * 8 + struct.pack('<I', TIB))
        uc.reg_write(UC_X86_REG_FS_BASE, TIB)
        uc.hook_add(UC_HOOK_CODE, self._stub, begin=STUB, end=STUB + 0xFFFFFF)
        uc.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, self._unmapped)
        uc.hook_add(UC_HOOK_MEM_FETCH_UNMAPPED, self._fetch)
        uc.hook_add(UC_HOOK_MEM_WRITE, self._write)
        uc.hook_add(UC_HOOK_BLOCK, self._block)

    def snap(self):
        self._snap = [(self.base[m.key] + va, bytes(self.uc.mem_read(self.base[m.key] + va, vs))) for m in self.mods for va, vs, _ in [m.sections['.data']]]
    def restore(self):
        for a, b in self._snap: self.uc.mem_write(a, b)

    # memory
    def r32(self, a): return struct.unpack('<I', self.uc.mem_read(a, 4))[0]
    def w32(self, a, v): self.uc.mem_write(a, struct.pack('<I', v & 0xFFFFFFFF))
    def cstr(self, a, n=256):
        if not a: return None
        try: b = bytes(self.uc.mem_read(a, n))
        except UcError:
            try: b = bytes(self.uc.mem_read(a, 0x1000 - a % 0x1000))
            except UcError: return None
        return b.split(b'\0')[0].decode('latin1')
    def where(self, a):
        for m in self.mods:
            b = self.base[m.key]
            if b <= a < b + m.size: return m, a - b
        return None, None
    def alloc(self, n, fill=0xCD):
        a = self.heap; self.obj0 = self.obj0 or a; self.heap += (n + 0x4F) & ~15; self.blocks[a] = n
        self.uc.mem_write(a, bytes([getattr(self, 'fill', fill)]) * min(n, 0x100000)); return a

    ASM = {'_ftol': '83ec08dd0c24585ac3', 'floor': 'dd442404c3', 'ceil': 'dd442404c3', 'atof': 'd9eec3', 'strtod': 'd9eec3', '_copysign': 'dd442404c3'}
    POP = {'GetProcAddress': 8, 'DisableThreadLibraryCalls': 4, 'GetDriveTypeA': 4, 'GetLogicalDriveStringsA': 8, 'GetVolumeInformationA': 32,
           'EnterCriticalSection': 4, 'LeaveCriticalSection': 4, 'InitializeCriticalSection': 4, 'DeleteCriticalSection': 4}
    def stubaddr(self, n):
        if n not in self.stub:
            a = STUB + 0x100 + 16 * len(self.stub); self.stub[n] = a; self.names[a] = n
            self.uc.mem_write(a, bytes.fromhex(self.ASM.get(n, 'c3')))
        return self.stub[n]
    def args(self, n=8):
        sp = self.uc.reg_read(UC_X86_REG_ESP); return struct.unpack(f'<{n}I', self.uc.mem_read(sp + 4, 4 * n))
    def _stub(self, uc, a, size, _):
        n = self.names.get(a)
        if n is None: return
        g = self.args(); ret = self.r32(uc.reg_read(UC_X86_REG_ESP)); v = 0
        if n == 'GetProcAddress': v = self.stubaddr(self.cstr(g[1]) or '?')
        elif n in ('mem_sys_alloc', 'malloc', '??2@YAPAXI@Z'): v = self.alloc(g[0])
        elif n in ('mem_sys_realloc', 'realloc'):
            v = self.alloc(g[1])
            if g[0]: uc.mem_write(v, bytes(uc.mem_read(g[0], min(g[1], self.blocks.get(g[0], 0)))))
        elif n in ('_onexit', '__dllonexit'): v = g[0]
        elif n == '_initterm': v = 0
        elif n in ('memcpy', 'memmove'): uc.mem_write(g[0], bytes(uc.mem_read(g[1], g[2]))); v = g[0]
        elif n in ('_stricmp', '_strcmpi'): x, y = self.cstr(g[0]) or '', self.cstr(g[1]) or ''; v = (x.lower() > y.lower()) - (x.lower() < y.lower())
        elif n == 'strncmp': x, y = (self.cstr(g[0]) or '')[:g[2]], (self.cstr(g[1]) or '')[:g[2]]; v = (x > y) - (x < y)
        elif n == 'strchr':
            x = self.cstr(g[0]) or ''; i = x.find(chr(g[1] & 255)) ; v = g[0] + i if i >= 0 else 0
        elif n == 'sys_library': v = self.alloc(0x200, 0)      # dll process object
        if n not in ('mem_sys_alloc', 'malloc', 'memcpy', 'memmove'): self.calls.append((n, g, ret))
        if n == 'sprintf': uc.mem_write(g[0], (self.cstr(g[1]) or '').encode('latin1') + b'\0')
        if n in self.ASM: return
        uc.reg_write(UC_X86_REG_EAX, v & 0xFFFFFFFF)
        if n in self.POP:
            sp = uc.reg_read(UC_X86_REG_ESP); uc.reg_write(UC_X86_REG_ESP, sp + 4 + self.POP[n]); uc.reg_write(UC_X86_REG_EIP, ret)
    def _unmapped(self, uc, acc, a, size, v, _):
        self.notes['unmapped data'] += 1; self.nun += 1
        if self.nun > 200: return False
        try: uc.mem_map(a & ~0xFFF, 0x2000)
        except UcError:
            try: uc.mem_map(a & ~0xFFF, 0x1000)
            except UcError: return False
        self.extra = getattr(self, 'extra', []); self.extra.append(a & ~0xFFF); return True
    def _fetch(self, uc, acc, a, size, v, _):
        sp = uc.reg_read(UC_X86_REG_ESP); self.notes[f'call to unbound {a:#x} from {self.r32(sp):#x}'] += 1
        p = a & ~0xFFF; self.extra = getattr(self, 'extra', [])
        try: uc.mem_map(p, 0x1000); self.extra.append(p)
        except UcError: pass
        try: uc.mem_write(a, b'\xc3' * min(16, p + 0x1000 - a)); uc.reg_write(UC_X86_REG_EAX, 0); return True
        except UcError: return False
    def _write(self, uc, acc, a, size, v, _):
        if self.writes is not None and len(self.writes) > 200000: uc.emu_stop(); return    # runaway rep stos on scratch data
        if self.writes is not None:
            f = None
            if self.trace is not None and self.obj0 and a >= HEAP and a < STACK:       # innermost active frame whose `this` is the object itself
                sp = uc.reg_read(UC_X86_REG_ESP)
                f = next((x[0] for x in reversed(self.trace_stack) if x[1] >= sp and x[2] == self.obj0), None)
            self.writes.append((a, size, v & ((1 << 8 * size) - 1), uc.reg_read(UC_X86_REG_EIP), f))
    def _block(self, uc, a, size, _):
        if self.trace is None: return
        sp = uc.reg_read(UC_X86_REG_ESP)
        while self.trace_stack and self.trace_stack[-1][1] < sp: self.trace_stack.pop()      # every block: a return makes esp rise above the entry value
        if a in self.fstart():
            if self.trace_stack and self.trace_stack[-1][1] == sp: self.trace_stack.pop()       # tail jump
            cx = uc.reg_read(UC_X86_REG_ECX); self.trace_stack.append((a, sp, cx)); self.trace.append((len(self.trace_stack), a, cx, len(self.writes or ())))
    def fstart(self):
        if not hasattr(self, '_fs'): self._fs = {self.base[m.key] + r for m in self.mods for r in func_starts(m)}
        return self._fs

    def call(self, a, args=(), ecx=0, limit=3000000, writes=False, trace=False):
        """cdecl/thiscall call at absolute address; returns (eax, error|None)"""
        uc = self.uc; sp = STACK + 0x1F0000 - 4 * len(args) - 4
        self.w32(sp, END); [self.w32(sp + 4 + 4 * i, v) for i, v in enumerate(args)]
        self.w32(TIB, 0xFFFFFFFF); uc.reg_write(UC_X86_REG_FPCW, 0x27F); uc.reg_write(UC_X86_REG_FPTAG, 0xFFFF); uc.reg_write(UC_X86_REG_FPSW, 0)
        for r in (UC_X86_REG_EAX, UC_X86_REG_EDX, UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP): uc.reg_write(r, 0)
        uc.reg_write(UC_X86_REG_ESP, sp); uc.reg_write(UC_X86_REG_ECX, ecx)
        self.writes = [] if writes or trace else None; self.trace = [] if trace else None; self.trace_stack = []; self.calls = []; self.nun = 0
        try: uc.emu_start(a, END, count=limit); err = None if uc.reg_read(UC_X86_REG_EIP) == END else 'limit'
        except UcError as e: err = f'{e} at {uc.reg_read(UC_X86_REG_EIP):#x}'
        for p in getattr(self, 'extra', []): 
            for q in (p, p + 0x1000):
                try: uc.mem_unmap(q, 0x1000)
                except UcError: pass
        self.extra = []; return uc.reg_read(UC_X86_REG_EAX), err


def init_table(m):
    """C++ static initialiser table: args of `_initterm(first, last)` in the CRT startup (two consecutive push imm32 + call)."""
    best = []
    t = m.read(m.text[0], m.text[1] - m.text[0])
    for x in re.finditer(rb'\x68(....)\x68(....).{0,12}?\xe8', t, re.S):
        e, s = (struct.unpack('<I', g)[0] - m.base for g in x.groups())
        if m.section_of(s) == '.data' and m.section_of(e) == '.data' and 0 < e - s < 0x4000 and (e - s) % 4 == 0:
            f = [m.u32(p) for p in range(s, e, 4)]
            if all(v == 0 or m.in_text(v - m.base) for v in f): best.append((s, [v - m.base for v in f if v]))
    return best


def boot(keys=('p3shared', 'pmd', 'duke_base'), target='duke_base'):
    """Emulator with all static initialisers run. Returns (emu, init log [(init rva, [(rva,size,value)], calls, err)])."""
    e = Emu(keys); log = []
    for m in e.mods:
        for s, fs in init_table(m):
            for f in fs:
                r = e.call(e.base[m.key] + f, writes=True)
                if m.key == target: log.append((f, [(a - e.base[target], n, v) for a, n, v, *_ in e.writes if e.where(a)[0] is m], e.calls, r[1]))
        if m.key == 'p3shared':   # binds the engine interface pointers and selects the C++ math routines
            D = {n: r for _, r, n in m.exports}; x = e.alloc(0x200, 0)
            e.shared_err = [e.call(e.base[m.key] + D['DLL_register'], [x])[1], e.call(e.base[m.key] + D['?p3d_init_cpu_trampoline@@YAXI_N0@Z'], [0, 0, 0])[1]]
    return e, log



# ---------------------------------------------------------------- class model
def split_name(n):
    """'?init@entity_t@@UAEXXZ' -> ('init', 'entity_t', '@@UAEXXZ'); ctor/dtor -> ('??0', cls, tail)"""
    x = re.match(r'(\?\?_?[0-9A-Z])([A-Za-z]\w*)(@@.*)$', n) or re.match(r'\?(\w+)@(\w+)(@@.*)$', n)
    return x.groups() if x else None


def codeview_slots():
    """{class: {slot: method}} of the CodeView declarations in db/pmd_types.h (no mangled signature kept)"""
    out = {}; c = None; f = ROOT / 'db/pmd_types.h'
    for l in f.read_text().splitlines() if f.exists() else ():
        x = re.match(r'(?:class|struct) (\w+)[^;]*\{', l); c = x[1] if x else None if l.startswith('}') else c
        x = re.match(r'\s+virtual .*?(~?\w+)\(.*// vslot (\d+)', l)
        if c and x: out.setdefault(c, {})[int(x[2])] = x[1]
    return out


class Model:
    """Everything keyed by (module, vtable rva)."""
    def __init__(self, target='duke_base'):
        keys = ('p3shared', 'pmd', 'duke_base') if target == 'duke_base' else ('p3shared', target) if target != 'p3shared' else ('p3shared',)
        self.e, self.init = boot(keys, target); e = self.e; m = self.m = mod(target); self.B = e.base[target]
        self.vt = {(k, v): t for k in keys for v, t in vtables(mod(k)).items()}
        self.chain = {}; self.edge_ev = collections.defaultdict(collections.Counter); self.owner = {}; self.classes = []; self.reg = []
        if target == 'duke_base': self.register()
        else: e.snap()
        self.scratch(); self.names()

    def register(self):
        e, m = self.e, self.m; D = {n: r for _, r, n in m.exports}
        self.reg_err = [e.call(self.B + D['DLL_register'], [e.alloc(0x200, 0)], limit=50000000)[1]]; self.reg = e.calls
        self.reg_err.append(e.call(self.B + D['DLL_game_init'], [e.alloc(0x200, 0)], limit=50000000)[1]); self.reg += e.calls
        self.iface = {}                      # duke global -> engine function name (GetProcAddress results)
        for r in range(m.sections['.data'][0], sum(m.sections['.data'][:2]) - 3, 4):
            v = e.r32(self.B + r)
            if STUB < v < STUB + 0xFFFFFF: self.iface[r] = e.names.get(v)
        e.snap(); self.classes = self.factories()

    def levels(self):
        """{table: {offset: (size, value)}} stores of each class's own constructor body and of members it constructs, over all objects built"""
        lv = collections.defaultdict(dict)
        for q in self.classes:
            if not q['chain']: continue
            fr = {}
            for a, n, v, pc, f in q['writes']:
                if a == q['obj'] and f and self.key(v) in q['chain']: fr[f] = self.key(v)        # last vptr a constructor stores is its class
            for a, n, v, pc, f in q['writes']:
                k = fr.get(f); o = a - q['obj']
                if k and o and not (n == 1 and v == 0xCD): lv[k][o] = (n, v)
        return lv

    def key(self, a):
        m, r = self.e.where(a); return (m.key, r) if m and (m.key, r) in self.vt else None

    def observe(self, a, args=(), obj=None, size=0x4000):
        """Call `a` (thiscall on a scratch object, or a factory that allocates it); returns dict(obj, size, vptrs, frames, err)."""
        e = self.e; e.restore(); ob = obj
        if ob: size0 = size
        e.obj0 = ob; r, err = e.call(a, args, ecx=ob or 0, trace=True, limit=400000)
        if not ob: ob = r; size0 = e.blocks.get(r)
        w = [x for x in e.writes if ob and ob <= x[0] < ob + (size0 or 0)]
        v = [(x[0] - ob, self.key(x[2]), e.where(x[3])) for x in w if x[1] == 4 and self.key(x[2])]
        fr = [(d, t, c - ob) for d, t, c, _ in e.trace if ob and 0 <= c - ob < (size0 or 0)]
        return dict(obj=ob, size=size0, vptrs=v, frames=fr, err=err, writes=w)

    def add_chain(self, vp, how):
        c = [k for o, k, _ in vp if o == 0]; c = [k for i, k in enumerate(c) if i == 0 or c[i - 1] != k]
        for a, b in zip(c, c[1:]): self.edge_ev[(b, a)][how] += 1
        return c

    def factories(self):
        e = self.e; out = []
        for n, g, ret in self.reg:
            if n != 'script_register': continue
            name, cat, a3, a4, wrap, dele, fac = g[:7]; o = self.observe(fac)
            if o['err']: e.fill = 0; o = self.observe(fac); del e.fill       # members the constructor never sets: retry on zeroed memory
            c = self.add_chain(o['vptrs'], 'ctor'); top = c[-1] if c else None; mem = bytes(e.uc.mem_read(o['obj'], o['size'])) if o['obj'] else b''
            ctor = next((t for d, t, off in o['frames'] if off == 0), None)
            rec = dict(name=e.cstr(name), category=e.cstr(cat), order=len(out), flag3=a3, flag4=a4, spawn=wrap, deleter=dele, factory=fac,
                       registered_by=ret, size=o['size'], ctor=ctor, chain=c, err=o['err'], frames=o['frames'], writes=o['writes'], obj=o['obj'], vptrs=o['vptrs'], mem=mem)
            if top: self.owner.setdefault(top, []).append(rec)
            out.append(rec)
        return out

    def ident(self, k):
        """slot0/slot1 of a table in the entity family -> (evalue root addr, classname string, getter rva)"""
        m, v = k; M = mod(m); B = self.e.base[m]; r = []
        for s in (0, 1):
            t = M.u32(v + 4 * s) - M.base; c = M.read(t, 7); i = resolve(M, t)
            if i:
                q = mod('p3shared'); t = next((x for _, x, n in q.exports if n == i[1]), None); c = q.read(t, 7) if t else b''; BB = self.e.base['p3shared']; qb = q.base
            else: BB, qb = B, M.base
            a = None
            if c[:1] == b'\xb8' and c[5:6] == b'\xc3': a = struct.unpack_from('<I', c, 1)[0] - qb + BB
            elif c[:1] == b'\xa1' and c[5:6] == b'\xc3': a = self.e.r32(struct.unpack_from('<I', c, 1)[0] - qb + BB)
            r.append((a, i[1] if i else None, t))
        return r

    def scratch(self):
        """Chains from every function that stores a vptr (constructors ascend, destructors descend) and from exported constructors."""
        e = self.e; self.fn_vp = {}
        for (k, v), t in list(self.vt.items()):
            for st in t['stores']:
                f = func_of(mod(k), st)
                if (k, f) in self.fn_vp: continue
                ob = e.alloc(0x3000, 0); o = self.observe(e.base[k] + f, [0, 0, 0, 0], ob, 0x3000)
                self.fn_vp[(k, f)] = o
        self.exp_owner = {}
        P = mod('p3shared')
        for _, r, n in P.exports:
            s = split_name(n)
            if s and s[0] in ('??0', '??1') and P.in_text(r):
                ob = e.alloc(0x3000, 0); o = self.observe(e.base['p3shared'] + r, [0, 0, 0, 0], ob, 0x3000)
                c = [k for off, k, _ in o['vptrs'] if off == 0]
                if not c: continue
                if s[0] == '??0': self.add_chain(o['vptrs'], 'ctor'); self.exp_owner[c[-1]] = (s[1], n)
                else: self.exp_owner.setdefault(c[0], (s[1], n))
        # local constructors/destructors: direction told by the scalar deleting destructor / slot identity
        kids = {b for b, a in self.edge_ev}
        for (k, f), o in self.fn_vp.items():
            c = [x for off, x, _ in o['vptrs'] if off == 0]; c = [x for i, x in enumerate(c) if i == 0 or c[i - 1] != x]
            if len(c) < 2: continue
            up = sum((b, a) in self.edge_ev for a, b in zip(c, c[1:])); dn = sum((a, b) in self.edge_ev for a, b in zip(c, c[1:]))
            n = [self.vt[x]['n'] for x in c]
            if up > dn or (up == dn and n[-1] > n[0]) : [self.edge_ev[(b, a)].update(['ctor-local']) for a, b in zip(c, c[1:])]
            elif dn > up or n[-1] < n[0]: [self.edge_ev[(a, b)].update(['dtor-local']) for a, b in zip(c, c[1:])]
        self.base = {}
        for (b, a), ev in self.edge_ev.items():
            self.base.setdefault(b, collections.Counter())[a] += sum(ev.values())
        self.conflicts = {b: c for b, c in self.base.items() if len(c) > 1}
        self.base = {b: c.most_common(1)[0][0] for b, c in self.base.items()}

    def anc(self, k):
        s = []
        while k in self.base and self.base[k] not in s: k = self.base[k]; s.append(k)
        return s

    def intro(self, k, i):
        """top-most ancestor-or-self whose table already has slot i"""
        t = k
        for a in self.anc(k):
            if self.vt[a]['n'] > i: t = a
            else: break
        return t

    def names(self, seed={}):
        self.vname = {}
        fam = {k for k in self.vt if any(self.exp_owner.get(a, ('',))[0] == 'entity_base_t' for a in [k] + self.anc(k))}; self.family = fam
        seen = collections.Counter()
        for k in self.vt:
            if k in self.exp_owner: self.vname[k] = (self.exp_owner[k][0], 'mangled')
            elif k in fam:
                s = self.ident(k)[1]; b = self.base.get(k); cn = self.e.cstr(s[0]) if s[0] else None
                own = not (b and self.ident(b)[1][2] == s[2])      # a class without its own getter inherits its parent's
                if k in self.owner and not (cn and own): self.vname[k] = (self.owner[k][0]['name'], 'registration')
                elif cn and own: self.vname[k] = (cn, 'string')
        # slot names: exact where some module's table holds an import thunk; else export names of the slot's address
        self.slot = {}; imp = collections.defaultdict(set); exp = {}
        for k in self.vt:
            M = mod(k[0])
            for i in range(self.vt[k]['n']):
                t = M.u32(k[1] + 4 * i) - M.base; r = resolve(M, t); q = (self.intro(k, i), i)
                if r and r[1] != '_purecall':
                    s = split_name(r[1]); s and imp[q].add((s[0], s[2]))
                elif k[0] == 'p3shared':
                    an = {self.exp_owner[a][0] for a in [k] + self.anc(k) if a in self.exp_owner}
                    c = {(s[0], s[2]) for n in exports_at(M).get(t, []) for s in [split_name(n)] if s and s[1] in an and s[2][2:3] == 'U'}
                    if c: exp[q] = exp[q] & c if q in exp else c      # every table must be able to carry the name
        for q, c in seed.items(): imp[q] |= c
        self.imp = {q: c for q, c in imp.items() if q[0][0] == 'p3shared'}
        for q in set(imp) | set(exp): self.slot[q] = [x + ('import',) for x in imp[q]] if imp.get(q) else [x + ('export',) for x in exp[q]]
        cv = codeview_slots()
        for k, (n, _) in self.exp_owner.items():
            for i, x in cv.get(n, {}).items():
                q = (self.intro(k, i), i)
                if x[0] != '~' and i < self.vt[k]['n'] and not self.slot.get(q): self.slot[q] = [(x, '', 'codeview')]
        # an import thunk names its slot exactly; an address shared by several exports (/OPT:ICF) leaves candidates, reduced by
        # elimination: a method already placed in another slot of the same lineage cannot name this one
        self.slotname = {}; self.slotamb = {q: list(c) for q, c in self.slot.items() if c}
        while True:
            new = {q: c[0] for q, c in self.slotamb.items() if len({x[:2] for x in c}) == 1}
            if not new: break
            self.slotname.update(new); [self.slotamb.pop(q) for q in new]
            used = collections.defaultdict(set); [used[k].add(v[:2]) for (k, i), v in self.slotname.items()]
            for q, c in self.slotamb.items():
                u = set().union(*(used[a] for a in [q[0]] + self.anc(q[0]))); self.slotamb[q] = [x for x in c if x[:2] not in u] or c

    def slotinfo(self, k, i):
        """-> (target rva, import name|None, slot method (method, tail)|None, inherited?)"""
        M = mod(k[0]); t = M.u32(k[1] + 4 * i) - M.base; r = resolve(M, t); b = self.base.get(k); inh = False
        if b and self.vt[b]['n'] > i:
            N = mod(b[0]); u = N.u32(b[1] + 4 * i) - N.base; q = resolve(N, u)
            if b[0] == k[0]: inh = u == t
            if not inh and r:
                inh = (q and q[1] == r[1]) or (b[0] == 'p3shared' and r[1] in exports_at(N).get(u, []))
        return t, r[1] if r else None, self.slotname.get((self.intro(k, i), i)), bool(inh)



def rid(k): return f'{k[0]}:{k[1]:#x}' if k else None


def rows(M, target, done):
    """-> (class rows, vtable rows, {function key: set of names})"""
    e = M.e; C, V = [], []; fn = collections.defaultdict(set); m = M.m; rel = lambda a: e.where(a)[1] if a else None
    reg = {c['chain'][-1]: c for c in M.classes if c['chain']}; lv = M.levels() if M.classes else {}; kids = collections.defaultdict(list); [kids[b].append(k) for k, b in M.base.items()]
    for k in sorted(M.vt):
        if k[0] in done: continue
        K = mod(k[0]); b = M.base.get(k); n = M.vt[k]['n']; nm = M.vname.get(k); slots = []; ov = 0
        bn = M.vt[b]['n'] if b else 0
        for i in range(n):
            t, imp, sn, inh = M.slotinfo(k, i)
            if inh: continue
            ov += i < bn; row = [i, h(t)]
            if imp: row += [imp, 'import']
            else:
                cls = nm[0] if nm else '?'; ex = exports_at(K).get(t, [])
                if ex and sn and f'?{sn[0]}@{cls}{sn[1]}' in ex: row += [f'?{sn[0]}@{cls}{sn[1]}', 'export']
                elif len(ex) == 1: row += [ex[0], 'export']
                elif sn and not sn[1]: row += [f'{cls}::{sn[0]}', 'codeview vslot']
                elif sn: row += [(f'?{sn[0]}@{cls}{sn[1]}' if sn[0][0] != '?' else sn[0] + cls + sn[1]), 'mangled via vtable slot']
                elif i == 2 and k in M.family: row += [f'??_G{cls}@@UAEPAXI@Z', 'mangled via vtable slot']
                if ex: row[2:] and row.append(len(ex)) if len(ex) > 1 else None
                if len(row) > 2: fn[(k[0], t)].add((row[2], row[3], i, rid(M.intro(k, i))))
            slots.append(row)
        V.append(dict(vtable=rid(k), cls=nm[0] if nm else None, name_src=nm[1] if nm else 'unknown', base=rid(b), base_cls=(M.vname.get(b) or [None])[0], n=n, new=n - bn, overrides=ov, slots=slots))
        up = [f for (kk, f), o in M.fn_vp.items() if kk == k[0] and (c := [x for off, x, _ in o['vptrs'] if off == 0]) and c[-1] == k and (len(set(c)) == 1 or M.base.get(c[-1]) == c[-2])]
        dn = None
        if n > 2:
            sdd = K.u32(k[1] + (8 if k in M.family else 0)) - K.base; ob = e.alloc(0x3000, 0); o = M.observe(e.base[k[0]] + sdd, [0], ob, 0x3000)
            dn = [x for off, x, _ in o['vptrs'] if off == 0]; w = [p for off, x, p in o['vptrs'] if off == 0 and x == k]
            dt = func_of(K, w[0][1]) if w and w[0][0] and w[0][0].key == k[0] else None
        else: sdd = dt = None
        imp_d = False
        if k in M.family and sdd and dt is None and not resolve(K, sdd):       # `??_G` calls ~T first; an implicit ~T only jumps to the base destructor and stores no vptr
            for ad, sz, mn, op in cs.disasm_lite(K.read(sdd, 16), sdd):
                if mn == 'call' and op[:2] == '0x': dt = int(op, 16); imp_d = True; break
        r = reg.get(k)
        ctor = r and rel(r['ctor'])
        if r:
            w = [p for off, x, p in r['vptrs'] if off == 0 and x == k]
            if ctor is None or w and func_of(w[-1][0], w[-1][1]) == rel(r['factory']): ctor = 'inlined in factory'     # implicit constructor
        if not r:
            c = [f for f in up if f not in (dt, sdd)]; ctor = c[0] if len(c) == 1 else None
        rec = dict(id=rid(k), name=nm[0] if nm else None, name_src=nm[1] if nm else 'unknown', base=rid(b), base_name=(M.vname.get(b) or [None])[0],
                   evidence=dict(M.edge_ev[(k, b)]) if b else {}, depth=len(M.anc(k)), root=(M.vname.get((M.anc(k) or [k])[-1]) or [None])[0],
                   size=h(r['size']) if r else None, ctor=h(ctor) if isinstance(ctor, int) else ctor, dtor=h(dt), scalar_deleting_dtor=h(sdd) if k in M.family else None, implicit=[x for x, y in (('ctor', ctor == 'inlined in factory'), ('dtor', imp_d)) if y], slots=n, new_slots=n - bn, overrides=ov)
        if k in M.family:
            (root, ri, rf), (cn, ci, cf) = M.ident(k); rm, rr = e.where(root) if root else (None, None)
            rec.update(classname=e.cstr(cn) if cn else None, own_getter=h(cf) if not ci and nm and nm[1] != 'registration' or (k[0] == 'p3shared' and not ci) else None, evalue_root=f'{rm.key}:{rr:#x}' if rm else None)
        if r:
            rec.update(category=r['category'], order=r['order'], flags=[r['flag3'], r['flag4']], factory=h(rel(r['factory'])), spawn_fn=h(rel(r['spawn'])), delete_fn=h(rel(r['deleter'])),
                       registered_at=h(rel(r['registered_by'])), registered_as=[c['name'] for c in M.classes if c['chain'] and c['chain'][-1] == k])
            emb = {}
            for off, x, _ in r['vptrs']:
                if off and M.vname.get(x): emb[off] = M.vname[x][0]
                elif off: emb[off] = rid(x)
            rec['embedded'] = [[h(o), c] for o, c in sorted(emb.items())]
        if k in lv:
            b0 = max((o + x[0] for o, x in lv[k].items()), default=0); own = {o: x for o, x in lv[k].items() if o >= 0x74}
            if not r and own:       # size of a class never allocated itself: after its last own store, before the first store of any derived class's own member
                nx = [min(o for o in lv[c] if o >= b0) for c in kids[k] if c in lv and any(o >= b0 for o in lv[c])]
                rec['size_range'] = [h(b0), h(min(nx + [reg[c]['size'] for c in kids[k] if c in reg])) if nx or any(c in reg for c in kids[k]) else None]
            f = lambda n, v: v if n < 4 or v < 0x1000 else (lambda w: f'&{w[0].key}:{w[1]:#x}' if w[0] else '&heap' if HEAP <= v < STACK else hex(v))(e.where(v))
            runs = []
            for o, (n, v) in sorted(own.items()):
                if runs and runs[-1][1] == n and runs[-1][2] == v and runs[-1][0] + n * runs[-1][3] == o: runs[-1][3] += 1
                else: runs.append([o, n, v, 1])
            rec['ctor_stores'] = [[h(o), n, f(n, v)] + [c] * (c > 1) for o, n, v, c in runs]        # [offset, size, value(, repeat)]
        C.append(rec)
    return C, V, fn


def dump(path, rows, **head):
    with open(path, 'w', newline='\n') as f:
        f.write('{\n' + ''.join(f'{json.dumps(k)}: {json.dumps(v)},\n' for k, v in head.items()) + '"rows": [\n' + ',\n'.join(json.dumps(r) for r in rows) + '\n]}\n')


def build():
    order = ('p3shared', 'duke_base') + tuple(k for k in FIRST_PARTY if k not in ('p3shared', 'duke_base', 'pmd'))
    C, V, F, done, seed = [], [], {}, set(), collections.defaultdict(set); models = {t: Model(t) for t in order}
    for M in models.values():
        for q, c in M.imp.items(): seed[q] |= c
    for M in models.values(): M.names(seed)
    for t in order:
        c, v, f = rows(models[t], t, done); C += c; V += v; F.update(f)
        done.add(t); done |= {'pmd'} if t == 'duke_base' else set()
    return C, V, F, models


def registries(M):
    """Console variables, commands and resource loaders of every module (emulated DLL_register; prism3d: immediate pushed before the
    call), and tables of identifier strings (enumerator names, event names) with the number of identical copies in the image."""
    out = {'cvars': [], 'commands': [], 'loaders': [], 'name_tables': []}
    def add(m, n, a, rd):          # cvar_t: 0xD0 bytes, name[32], default[64], flags +0x60, set callback +0x64
        if n == 'cvar_register_variable':
            f, cb = struct.unpack('<II', rd(a + 0x60, 8)); z = lambda b: b.split(b'\0')[0].decode('latin1')
            out['cvars'].append([m.key, z(rd(a, 32)), h(a), z(rd(a + 32, 64)), f, h(cb - m.base) if cb else None])
        elif n == 'cmd_register_command':
            nm, fn = struct.unpack('<II', rd(a, 8)); out['commands'].append([m.key, m.cstr(nm - m.base), h(a), h(fn - m.base)])
    for t in FIRST_PARTY:
        m = mod(t)
        if t == 'prism3d':
            ex = {r: n for _, r, n in m.exports}
            for x in range(m.text[0] + 5, m.text[1] - 5):
                if m.img[x] == 0xE8 and m.img[x - 5] == 0x68:
                    n = ex.get(x + 5 + struct.unpack_from('<i', m.img, x + 1)[0]); a = m.u32(x - 4) - m.base
                    if n in ('cvar_register_variable', 'cmd_register_command') and m.section_of(a) == '.data': add(m, n, a, m.read)
            continue
        if t == 'duke_base': reg = M.reg
        elif t == 'p3shared': continue
        else:
            e, _ = boot(('p3shared', t), t); e.call(e.base[t] + next(r for _, r, n in m.exports if n == 'DLL_register'), [e.alloc(0x200, 0)], limit=5000000); reg = e.calls
        b = BASES.get(t, ORPHAN)
        for n, g, _ in reg:
            if n == 'mm_register_loader': out['loaders'].append([t, h(g[1] - b)])
            elif m.section_of(g[0] - b) == '.data': add(m, n, g[0] - b, m.read)
    m = M.m; rel = set(m.relocs); va, vs, _ = m.sections['.data']; c = collections.defaultdict(list); run = []
    for r in range(va, va + vs, 4):          # enumerator names: runs of pointers to PREFIX_name strings with one prefix
        v = m.u32(r) - m.base; x = re.fullmatch(r'([A-Z]{2,5}_)\w+', m.cstr(v)) if r in rel and m.section_of(v) == '.data' else None
        if run and not (x and run[-1][1][1] == x[1]):
            if len(run) > 3: c[tuple(q[0] for _, q in run)].append(run[0][0])
            run = []
        if x: run.append((r, x))
    out['name_tables'] = [{'names': list(k), 'copies': len(a), 'at': [h(x) for x in a]} for k, a in sorted(c.items(), key=lambda q: -len(q[1]))]
    return out


if __name__ == '__main__':
    C, V, F, models = build(); M = models['duke_base']
    un = {k: v for k, v in F.items() if len({x[0].split('@')[0] for x in v if x[1] != 'import'}) == 1}
    summary = dict(vtables=dict(collections.Counter(v['vtable'].split(':')[0] for v in V)), named_tables=sum(v['cls'] is not None for v in V),
                   functions_with_slot_name=dict(collections.Counter(k[0] for k in F)), unique_method_name=dict(collections.Counter(k[0] for k in un)),
                   unique_not_exported=dict(collections.Counter(k[0] for k, v in un.items() if all(x[1] in ('mangled via vtable slot', 'codeview vslot') for x in v))))
    R = registries(M); print('registries', {k: len(v) for k, v in R.items()})
    if BUILD == 'gog': dump(ROOT / 'db/classes.json', C, registries=R, tool='tools/entities.py', registrations=len(M.classes), registered_tables=sum('order' in c for c in C), rows_total=len(C),  duke_base_sha256=mod('duke_base').sha256)
    if BUILD == 'gog': dump(ROOT / 'db/vtables.json', V, tool='tools/entities.py', slot_row='[slot, function rva, name, name source]; only slots that differ from the base table', summary=summary)
    print(json.dumps(summary, indent=1)); print('registrations', len(M.classes), 'errors', [c['name'] for c in M.classes if c['err']], M.reg_err)
    print('unnamed', [c['id'] for c in C if not c['name']])
