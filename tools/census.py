"""Function census: independent discovery, extents, byte accounting, features. Regenerates db/functions.json, db/bytes.json.
  python -I tools/census.py [--score]        (needs db/library.json from tools/libident.py)
  from census import functions, rows         functions('p3shared') -> list of rows; rows: see db/functions.json header

Model (VC6 /O2 /Gy): a function is one contiguous extent, starts 16-aligned, its switch tables follow the code, 0x90 pads inside
the COMDAT, 0xCC (LINK) pads after an extent that ends in tables or in packed code (CRT, EH funclets, import thunks).
--score rediscovers pmd (COFF symbols), prism3d and dukenukemmp (library symbols) WITHOUT their names and reports precision/recall.
"""
import bisect, collections, hashlib, json, re, struct, sys
from multiprocessing import Pool
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import FIRST_PARTY, MODULES, ROOT
from libident import BUILD, DB, image
import capstone
from capstone import x86

STOP = {'ret', 'retf', 'iretd', 'int3', 'hlt', 'ud2'}
JCC = {'loop', 'loope', 'loopne', 'jecxz', 'jcxz'}
ODD = {'pushal', 'popal', 'rdtsc', 'cpuid', 'bswap', 'emms', 'femms', 'pushfd', 'popfd', 'loop', 'loope', 'loopne', 'adc', 'sbb', 'xlatb',
       'jecxz', 'rcl', 'rcr', 'shld', 'shrd', 'bsf', 'bsr', 'lodsd', 'lodsb', 'stosw', 'cmpxchg', 'xadd', 'bt', 'fldcw', 'fnstcw', 'std', 'cld'}
FILL = re.compile(rb'(?:\x90|\xcc|\x8b\xff|\x8b\xc0|\x8d\x49\x00|\x8d\x40\x00|\x8d\x64\x24\x00|\x8d\x9b\0\0\0\0|\x8d\x80\0\0\0\0|\x8d\xa4\x24\0\0\0\0|\x05\0\0\0\0)+')   # VC/MASM alignment filler
Ins = collections.namedtuple('Ins', 'size kind target mnem ptrs var')   # ptrs: [(field rva, target rva)]


# attributions without a local copy of the library member
ATTR = {('ds8', '6489a6313a7e010a'): 'DX8.1 dxerr8.lib:DXGetErrorString8A (PROVEN, tools/libsrc.py)'}


def prev_lea(img, a):
    r = img[a + 1] & 7   # add r,imm32 / jmp r
    return r == 0 and img[a - 5] == 5 or img[a - 6] == 0x81 and img[a - 5] == 0xc0 + r


class Census:
    def __init__(s, key, lib=True, only_text=None):
        s.key, s.m = key, image(key); m = s.m
        s.lo, s.hi = m.text; s.base = m.base; s.rel = set(m.relocs); s.hasrel = bool(s.rel)
        s.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); s.cs.detail = True
        s.cache = {}; s.starts = {}; s.weak = {}; s.body = {}; s.tables = {}; s.notes = collections.Counter(); s.false = {}; s.extra = collections.defaultdict(set)
        s.libsecs, s.bind = [], {}
        if lib:
            L = json.loads((DB / 'library.json').read_text())
            s.libsecs = [dict(r, rva=int(r['rva'], 16)) for r in L['sections'] if r['module'] == key and r['code']]
        s.bind = {n: int(v, 16) for n, v in json.loads((DB / 'library.json').read_text())['bindings'][key].items()}
        s.libnames = {int(a, 16) for r in s.libsecs for a, _ in r['names']} | {r['rva'] for r in s.libsecs}
        s.libat = sorted((r['rva'], r['rva'] + r['size'], i) for i, r in enumerate(s.libsecs))

    # ---- decoding
    def ins(s, a):
        r = s.cache.get(a)
        if r is None:
            r = s.cache[a] = s._ins(a)
        return r

    def _ins(s, a):
        i = next(s.cs.disasm(s.m.read(a, min(16, s.hi - a)), a, 1), None) if s.lo <= a < s.hi else None
        if i is None: return Ins(1, 'bad', None, '(bad)', (), ())
        mn = i.mnemonic; tgt = None; kind = 'n'; op = i.operands
        if i.group(x86.X86_GRP_JUMP) or mn in JCC:
            cond = mn not in ('jmp', 'ljmp')
            if op and op[0].type == x86.X86_OP_IMM: tgt = op[0].imm & 0xffffffff; kind = 'jcc' if cond else 'jmp'
            else: kind = 'jmpi'
        elif mn in ('call', 'lcall'):
            if op[0].type == x86.X86_OP_IMM: tgt = op[0].imm & 0xffffffff; kind = 'call'
            else: kind = 'calli'
        elif mn in STOP: kind = 'stop'
        ptrs = []
        if s.hasrel:
            for f in s.m.relocs_in(a, a + i.size): ptrs.append((f, s.m.u32(f) - s.base))
        elif kind not in ('call', 'jmp', 'jcc'):
            for off, sz in ((i.disp_offset, i.disp_size), (i.imm_offset, i.imm_size)):
                if off and sz == 4 and a + off + 4 <= a + i.size:
                    v = s.m.u32(a + off) - s.base
                    if 0x1000 <= v < s.m.size: ptrs.append((a + off, v))
        return Ins(i.size, kind, tgt, mn, tuple(ptrs), tuple((o, n) for o, n in ((i.disp_offset, i.disp_size), (i.imm_offset, i.imm_size)) if o and n))

    # ---- seeds
    def seed(s, a, why):
        if s.lo <= a < s.hi and a not in s.false:
            if why not in ('library', 'call') and (j := bisect.bisect_right(s.libat, (a, 1 << 40, 0)) - 1) >= 0 and s.libat[j][0] <= a < s.libat[j][1] and a not in s.libnames: return
            s.starts.setdefault(a, set()).add(why)

    def prev_ok(s, a):
        """a is plausibly the first byte after a finished extent: 16-aligned after padding / ret / unconditional jump / start of text"""
        p = s.m.img
        return a == s.lo or a % 16 == 0 and (p[a - 1] in (0x90, 0xcc, 0xc3) or p[a - 3] == 0xc2 or p[a - 5] == 0xe9 or p[a - 2] == 0xeb or p[a - 1] == 0)

    def seeds(s):
        m = s.m
        if m.entry: s.seed(m.entry, 'entry')
        for o, a, n in m.exports: s.seed(a, 'export')
        s.init = []
        a, z = s.bind.get('___xc_a'), s.bind.get('___xc_z')
        if a and z:
            for p in range(a, z, 4):
                v = m.u32(p)
                if v:
                    v -= s.base; s.seed(v, 'static_init'); s.init.append(v)
                    for j in (v, v + 5):    # $E stub: [call init;] jmp init/atexit-registration
                        i = s.ins(j)
                        if i.kind in ('call', 'jmp'): s.seed(i.target, 'init_part')
                        if i.kind == 'jmp': break
        s.eh()
        p = m.img.find(b'\xff\x25', s.lo, s.hi)
        while p >= 0:   # LINK import thunks: jmp [IAT], packed, at least one neighbour or followed by int3
            if m.u32(p + 2) - s.base in m.imports and (m.img[p + 6:p + 8] == b'\xff\x25' and m.u32(p + 8) - s.base in m.imports or m.img[p - 6:p - 4] == b'\xff\x25' and m.u32(p - 4) - s.base in m.imports or p % 2 == 0 and m.img[p + 6] == 0xcc):
                s.seed(p, 'import_thunk')
            p = m.img.find(b'\xff\x25', p + 1, s.hi)
        if s.hasrel:
            for r in m.relocs:
                if not m.in_text(r) and r not in s.ehptr:
                    v = m.u32(r) - s.base
                    if m.in_text(v): s.dataptr[r] = v; s.seed(v, 'data_ptr')
        else:
            for n in ('.rdata', '.data'):
                va, vs, rs = m.sections[n]
                for r in range(va, va + min(vs, rs) - 3, 4):
                    v = m.u32(r) - s.base
                    if r not in s.ehptr and m.in_text(v):
                        s.dataptr[r] = v
                        if s.prev_ok(v): s.seed(v, 'data_ptr')
                        else: s.weak.setdefault(v, 'data_ptr_unaligned')

    def eh(s):
        """FuncInfo (magic 0x19930520): unwind funclets, catch handlers; all pointers there are owned by EH metadata"""
        m = s.m; s.ehptr = {}; s.funcinfo = {}; s.dataptr = {}; s.catch = set()
        V = lambda r: m.u32(r) - s.base
        p = m.img.find(b'\x20\x05\x93\x19')
        while p >= 0:
            sec = m.section_of(p)
            if p % 4 == 0 and sec in ('.rdata', '.data'):
                _, ns, um, nt, tb = struct.unpack_from('<5I', m.img, p)
                um -= s.base; tb -= s.base
                if ns < 5000 and nt < 1000 and (not ns or m.section_of(um)) and (not nt or m.section_of(tb)):
                    fi = s.funcinfo[p] = dict(states=ns, unwind=[], catch=[])
                    for i in range(ns):
                        if m.u32(um + 8 * i + 4): s.ehptr[um + 8 * i + 4] = 1; v = V(um + 8 * i + 4); fi['unwind'].append(v); s.seed(v, 'eh_unwind')
                    for i in range(nt):
                        _, _, _, nc, ha = struct.unpack_from('<5I', m.img, tb + 20 * i); ha -= s.base
                        for j in range(nc):
                            h = ha + 16 * j + 12; s.ehptr[h] = 1; v = V(h); fi['catch'].append(v); s.catch.add(v)
            p = m.img.find(b'\x20\x05\x93\x19', p + 1)
        s.scopes = {}
        s.scopetables = {struct.unpack('<I', x[1])[0] - s.base for x in re.finditer(rb'\x55\x8b\xec\x6a\xff\x68(.{4})\x68', m.img[s.lo:s.hi], re.S)}
        if h := s.bind.get('___except_handler3', s.bind.get('__except_handler3')):
            for x in re.finditer(rb'\x55\x8b\xec\x6a\xff\x68(.{4})\x68' + re.escape(struct.pack('<I', h + s.base)), m.img[s.lo:s.hi], re.S):
                f = s.lo + x.start(); at = struct.unpack('<I', x[1])[0] - s.base
                if m.section_of(at) in ('.rdata', '.data') and (r := s.scope(f, at)):
                    s.scopes[f] = r; s.extra[f] |= {v for _, v in r}; s.ehptr.update((q, 1) for q, _ in r)

    def scope(s, f, at):
        """__try: the frame of f names its scope table, records {enclosing record or -1, filter or 0, handler}. Filter and handler are code of f itself: [(address of the pointer, target)]"""
        out = []; n = 0
        while True:
            p = at + 12 * n; up, *v = struct.unpack_from('<iII', s.m.img, p)
            if not -1 <= up < n or not v[1] or n and p in s.scopetables: break
            if any(x and not f < x - s.base < s.hi for x in v): break
            out += [(p + 4 + 4 * i, x - s.base) for i, x in enumerate(v) if x]; n += 1
        return out

    # ---- one function
    def explore(s, f):
        """insns {addr: Ins}, tail targets, tables {base: (n, kind, dispatch)}; stops at other starts"""
        code, tails, tabs, flowinto, bad = {}, {}, {}, None, 0
        todo = [f, *s.extra[f]]
        while todo:
            a = todo.pop(); prev = None
            while a not in code:
                if a != f and a in s.starts: tails.setdefault(a, 'fall'); break
                b = s.m.img[a]
                if b in (0x90, 0xcc) and a != f:   # filler that runs to the next paragraph ends the extent
                    e = a
                    while e < s.hi and s.m.img[e] == b: e += 1
                    if e % 16 == 0 and (prev is None or prev.kind in ('call', 'calli', 'stop') or b == 0xcc): s.notes['noreturn_end'] += 1; break
                i = s.ins(a)
                if i.kind == 'bad': bad += 1; break
                code[a] = i; prev = i
                if i.kind == 'stop': break
                if i.kind in ('jcc', 'jmp'):
                    t = i.target
                    if t in s.starts and t != f: tails.setdefault(t, i.kind)
                    elif s.lo <= t < s.hi: todo.append(t)
                    else: bad += 1
                    if i.kind == 'jmp': break
                if i.kind == 'jmpi':
                    for fld, t in i.ptrs:
                        if s.m.in_text(t):
                            for e in s.table(f, a, t, code, tabs): todo.append(e)
                    if s.m.img[a] == 0xff and s.m.img[a + 1] >> 3 == 0x1c and prev_lea(s.m.img, a):
                        todo.append(a + i.size)      # computed jump into an unrolled run (hand written copy loops)
                    break
                if i.kind == 'n' and i.mnem == 'mov' and s.m.img[a] == 0xb8 and i.ptrs and f in s.ehparent and s.m.img[a + 5] == 0xc3 and s.m.in_text(i.ptrs[0][1]):
                    todo.append(i.ptrs[0][1])      # catch block continuation address
                a += i.size
        return code, tails, tabs, bad

    def table(s, f, at, t, code, tabs):
        """switch at `jmp [r*4+t]`: bounded by the guarding cmp/ja when visible, by relocations or plausibility otherwise"""
        m = s.m; bound = None; idx = None
        lin = sorted(a for a in code if at - 60 <= a < at)[-14:]
        for a in reversed(lin):
            i = code[a]
            for _, v in i.ptrs:
                if m.in_text(v) and idx is None and i.mnem in ('mov', 'movzx'): idx = v
            if i.mnem == 'cmp' and bound is None:
                b = m.img[a]; b1 = m.img[a + 1] if b not in (0x3d, 0x3c) else None
                bound = m.u32(a + 1) if b == 0x3d else m.img[a + 1] if b == 0x3c else m.img[a + 2] if b == 0x83 and b1 >> 6 == 3 else m.u32(a + 2) if b == 0x81 and b1 >> 6 == 3 else m.img[a + 2] if b == 0x80 and b1 >> 6 == 3 else None
                if bound is None: bound = -1
        if bound is not None and not 0 <= bound < 5000: bound = None
        ent = []; n = None
        if idx is not None and bound is not None:
            tabs[idx] = (bound + 1, 'index', at); n = max(m.read(idx, bound + 1)) + 1
        elif bound is not None: n = bound + 1
        if t % 4 and s.hasrel and t not in s.rel: pass
        k = 0
        while (n is None or k < n) and k < 3000:
            p = t + 4 * k
            if p + 4 > s.hi or (s.hasrel and p not in s.rel): break
            v = m.u32(p) - s.base
            if not (s.lo <= v < s.hi) or n is None and (p in code or p in s.starts or abs(v - f) > 0x8000 or k and p in tabs): break
            ent.append(v); k += 1
        if n is not None and k < n: s.notes['table_shorter_than_bound'] += 1
        if n is None: s.notes['table_unbounded'] += 1
        if ent: tabs[t] = (len(ent), 'jump', at)
        return ent

    # ---- fixpoint
    def discover(s):
        s.ehparent = {}
        s.seeds()
        for r, r1, i in s.libat:
            for a, n in s.libsecs[i]['names']: s.seed(int(a, 16), 'library')
            if not any(int(a, 16) == r for a, n in s.libsecs[i]['names']): s.seed(r, 'library')
            for a in s.libsecs[i]['labels']: s.weak.pop(int(a, 16), None)
        dirty = set(s.starts); rounds = 0
        while True:
            while dirty:
                new = set()
                for f in sorted(dirty):
                    if f not in s.starts: continue
                    s.body[f] = s.explore(f); code, tails, tabs, bad = s.body[f]
                    for a, i in code.items():
                        if i.kind == 'call' and s.lo <= i.target < s.hi and i.target != a + i.size:
                            if i.target not in s.starts: new.add(i.target)
                            s.seed(i.target, 'call')
                        if i.kind in ('n', 'calli'):
                            for fld, v in i.ptrs:
                                if s.m.in_text(v) and v not in tabs and s.m.img[a] in (0x68, 0xb8, 0xb9, 0xba, 0xbb, 0xbd, 0xbe, 0xbf, 0xc7) and fld == a + i.size - 4 and v not in s.catch:
                                    if s.prev_ok(v) or s.m.img[a] in (0x68, 0xc7) and s.hasrel and v not in code or s.m.img[a + 5] == 0xe8 and s.ins(a + 5).target == s.bind.get('_atexit'):
                                        if v not in s.starts and not (s.m.img[a] == 0xb8 and s.m.img[a + 5] == 0xc3 and not v % 16 == 0): new.add(v); s.seed(v, 'code_ptr')
                                        elif v in s.starts: s.seed(v, 'code_ptr')
                    # EH parent: push offset __ehhandler
                    for a, i in code.items():
                        if s.m.img[a] == 0x68 and i.ptrs or s.m.img[a] == 0xb8 and i.ptrs and a == f and s.m.img[a + 5] == 0xe8:   # or mov eax,h / call __EH_prolog
                            h = i.ptrs[0][1]
                            if s.m.in_text(h) and s.m.img[h] == 0xb8 and s.m.img[h + 5] == 0xe9 and (fi := s.m.u32(h + 1) - s.base) in s.funcinfo and f not in s.ehparent:
                                s.ehparent[f] = (h, fi); s.seed(h, 'eh_handler')
                                if h not in s.body: new.add(h)
                                s.extra[f] |= {c for c in s.funcinfo[fi]['catch']}; new.add(f)
                # functions whose body contains a new start must be cut
                ns = {a for a in new if a in s.starts}
                own = s.owners()
                redo = {own[a] for a in ns if a in own} | {f for f, b in s.body.items() if any(t not in s.starts for t in b[1])}
                dirty = ns | redo
            if not s.falsestarts() and not s.tailcalls() and not s.gaps(): break
            dirty = {f for f in s.starts if f not in s.body} | s.redo
            rounds += 1
        s.finish()

    def owners(s):
        return {a: f for f, b in s.body.items() for a in b[0]}

    def falsestarts(s):
        """weakly evidenced start entered by a jcc or by falling through from the preceding function: it is an inner label"""
        weak = {'gap', 'tail_jmp', 'code_ptr'} | (set() if s.hasrel else {'data_ptr'}); s.redo = set(); S = sorted(s.starts); n = 0
        masm = {a for r in s.libsecs if (r['compid'] or 0) >> 16 in (0, 14, 15, 18) for a in (int(x, 16) for x, _ in r['names'])}
        for g, f in zip(S, S[1:]):
            if g not in s.body or f not in s.starts or g not in s.starts: continue
            w = s.starts[f] - weak
            if not w or f in masm and w == {'library'}:
                # noreturn callees make a call run into filler, so a fall only counts when it is direct
                k = s.body[g][1].get(f)
                if k == 'jcc' or k == 'fall' and s.m.img[f - 1] not in (0x90, 0xcc): s.false[f] = s.starts.pop(f); s.body.pop(f); s.redo.add(g); n += 1
        for f, b in s.body.items():
            if any(t in s.false for t in b[1]): s.redo.add(f)
        return n

    def tailcalls(s):
        """contiguity: a body part behind the function's end, 16-aligned after filler and entered only by plain jmp, is another function"""
        s.redo = set(); n = 0
        for f in sorted(s.body):
            code, tails, tabs, bad = s.body[f]
            if not code: continue
            A = sorted(code); e = f; tbl = sorted((b, b + (n0 * 4 if k == 'jump' else n0)) for b, (n0, k, _) in tabs.items())
            back = [a for a in A if a < f]
            jcct = {i.target for i in code.values() if i.kind == 'jcc'} | {a + i.size for a, i in code.items() if i.kind in ('n', 'jcc', 'call', 'calli')}
            inner = {x for b, (n0, k, _) in tabs.items() if k == 'jump' for x in (s.m.u32(b + 4 * j) - s.base for j in range(n0))} | s.extra[f]
            for a in back + A:
                if (a < f or a > e and a % 16 == 0) and a not in s.starts and a not in s.false and a not in jcct and a not in inner and (s.m.img[a - 1] in (0x90, 0xcc) or not f <= a < f + 0x4000 and s.prev_ok(a)):
                    jm = [x for x, i in code.items() if i.kind == 'jmp' and i.target == a]
                    if jm and (a % 16 == 0 or not s.hasrel):
                        # loop heads placed after a jmp are re-entered from their own body: jump back out of the part means one function
                        part = [x for x in A if x >= a]
                        if a > f and any(code[x].kind in ('jcc', 'jmp') and f <= code[x].target < a for x in part): continue
                        s.seed(a, 'tail_jmp'); n += 1; break
                if a > e and e in dict(tbl): e = max(e, dict(tbl)[e])
                e = max(e, a + code[a].size)
        if n: s.redo = {f for f, b in s.body.items() if any(a in s.starts and a != f for a in b[0])}
        return n

    def gaps(s):
        """uncovered non-filler bytes: a candidate start is accepted only if it decodes to a clean end without touching known code"""
        cov = s.coverage(); n = 0; a = s.lo; img = s.m.img; s.redo = getattr(s, 'redo', set())
        while a < s.hi:
            if cov[a - s.lo]: a += 1; continue
            b = a
            while b < s.hi and not cov[b - s.lo]: b += 1
            p = a
            while p < b:
                if (r := FILL.match(img, p, b)): p = r.end()
                if p >= b: break
                if p in s.rejected or p in s.starts or p in s.false: p += 1; continue
                c = s.explore(p); code = c[0]
                ok = code and not c[3] and min(code) == p and max(x + i.size for x, i in code.items()) <= b + (0 if b < s.hi else 0) and \
                    not any(cov[x - s.lo] for x in code) and not (s.hasrel and p in s.rel) and any(i.kind in ('stop', 'jmp', 'jmpi') for i in code.values())
                if ok and s.hasrel:   # every relocation inside must be an instruction operand
                    flds = {fl for i in code.values() for fl, _ in i.ptrs}; e = max(x + i.size for x, i in code.items())
                    ok = all(r in flds or any(t <= r < t + 4 * n0 for t, (n0, k, _) in c[2].items() if k == 'jump') for r in s.m.relocs_in(p, e))
                if ok and (p % 16 == 0 or not (img[a - 1] in (0x90,)) ):
                    s.seed(p, 'gap'); n += 1; p = max(x + i.size for x, i in code.items())
                else: s.rejected.add(p); p += 1; break
            a = b
        return n
    rejected = None

    def coverage(s):
        c = bytearray(s.hi - s.lo)
        for f, (code, tails, tabs, bad) in s.body.items():
            if f not in s.starts: continue
            for a, i in code.items(): c[a - s.lo:a - s.lo + i.size] = b'\1' * i.size
            for b, (n, k, _) in tabs.items(): n *= 4 if k == 'jump' else 1; c[b - s.lo:b - s.lo + n] = b'\2' * n
        for r, e, i in s.libat:
            for x in range(r - s.lo, e - s.lo): c[x] = c[x] or 3
        return c

    # ---- extents, classification
    def finish(s):
        S = sorted(s.starts); m = s.m; s.funcs = []; s.conflicts = []
        owner = {}
        for k, f in enumerate(S):
            code, tails, tabs, bad = s.body[f]
            nxt = S[k + 1] if k + 1 < len(S) else s.hi
            A = sorted(code); inside = [a for a in A if f <= a < nxt]; out = [a for a in A if not f <= a < nxt]
            if out: s.conflicts.append((f, out[0], len(out)))
            ce = max((a + code[a].size for a in inside), default=f)
            te = max((b + n * (4 if k2 == 'jump' else 1) for b, (n, k2, _) in tabs.items() if f <= b < nxt), default=ce)
            s.funcs.append(dict(rva=f, code_end=ce, end=max(ce, te), nxt=nxt, code={a: code[a] for a in inside}, tabs={b: t for b, t in tabs.items() if f <= b < nxt}, tails=tails, bad=bad, out=len(out)))
        # library sections: extent of the last symbol reaches the section end
        s.libof = {}
        ls = [r for r, _, _ in s.libat]
        for F in s.funcs:
            j = bisect.bisect_right(ls, F['rva']) - 1
            if j >= 0 and F['rva'] < s.libat[j][1]:
                F['lib'] = s.libsecs[s.libat[j][2]]; F['end'] = min(F['nxt'], s.libat[j][1])

    def classify(s, F):
        m = s.m; f = F['rva']; n = F['end'] - f; b = m.read(f, n); why = s.starts[f]; code = F['code']
        T = [code[a] for a in sorted(code)]
        if b[:2] == b'\xff\x25' and n == 6 and T[0].ptrs and T[0].ptrs[0][1] in m.imports:
            # LINK's thunks are packed 6 bytes apart; a source-level one-line forwarder is a padded COMDAT
            return 'function' if f % 16 == 0 and m.img[f + 6] == 0x90 else 'import_thunk'
        if 'eh_unwind' in why: return 'eh_funclet'
        if 'eh_handler' in why or b[:1] == b'\xb8' and len(T) == 2 and T[1].kind == 'jmp' and (m.u32(f + 1) - s.base) in s.funcinfo: return 'eh_handler'
        if 'static_init' in why: return 'static_init'
        if f in s.atexit: return 'atexit_stub'
        if f in s.initpart: return 'static_init_body'
        if re.match(rb'(\x83[\xe9\xc1].|\x81[\xe9\xc1]....|\x2b\x49.)\xe9....$', b, re.S) and n < 12: return 'adjustor_thunk'
        if re.match(rb'\x8b\x01(\xff\x20|\xff\x60.|\xff\xa0....)$', b, re.S): return 'vcall_thunk'
        if n < 200 and re.search(rb'\xf6\x44\x24.\x02', b[:24], re.S) and b[-3:] == b'\xc2\x04\x00': return 'vector_deleting_dtor'
        if re.search(rb'\xf6(\x44\x24.|\x45\x08)\x01\x74', b, re.S) and b[-3:] == b'\xc2\x04\x00' and re.search(rb'\x8b[\xc6\xc7\xc3\xc5]', b[-14:]): return 'scalar_deleting_dtor'
        if n == 1 or all(i.mnem in ('ret', 'nop') for i in T): return 'empty'
        return 'function'

    def rows(s):
        m = s.m; by = {F['rva']: F for F in s.funcs}
        ate = {s.bind.get('_atexit'), s.bind.get('__onexit')} - {None}
        s.atexit, s.initpart = set(), set()
        def prt(F):   # follow a static initialiser: its body functions ($E jmp/call chain) and the atexit callback
            A = sorted(F['code']); last = None
            for a in A:
                i = F['code'][a]
                if i.mnem == 'push' and m.img[a] == 0x68 and i.ptrs and m.in_text(i.ptrs[0][1]): last = i.ptrs[0][1]
                if i.kind == 'call' and i.target in ate and last: s.atexit.add(last)
        for r in s.init:
            F = by[r]; prt(F)
            for i in F['code'].values():
                if i.kind in ('call', 'jmp') and i.target in by and i.target not in ate and F['end'] <= i.target <= F['end'] + 0x200 and i.target not in s.initpart \
                        and not s.starts[i.target] - {'call', 'tail_jmp', 'gap', 'init_part'} and len(F['code']) <= 3: s.initpart.add(i.target); prt(by[i.target])
        for r in list(s.initpart): prt(by[r])
        callers = collections.defaultdict(set); out = []
        for F in s.funcs:
            F['callees'] = sorted({i.target for i in F['code'].values() if i.kind == 'call' and i.target in by} | {t for t, k in F['tails'].items() if t in by})
            for c in F['callees']: callers[c].add(F['rva'])
        strs = s.strings()
        exp = collections.defaultdict(list)
        for o, a, n in m.exports: exp[a].append(n or f'#{o}')
        first = min((r for r, _, _ in s.libat), default=s.hi)
        for F in s.funcs:
            f, e = F['rva'], F['end']; k = s.classify(F); F['kind'] = k; C = F['code']; b = m.read(f, e - f)
            mask = bytearray(b); near = bytearray(b); refs, st, gl, im = [], set(), set(), set()
            for a, i in C.items():
                for fld, v in i.ptrs:
                    mask[fld - f:fld - f + 4] = b'\0\0\0\0'
                    if v in m.imports: im.add(v)
                    elif v in strs: st.add(v)
                    elif m.section_of(v) in ('.rdata', '.data'): gl.add(v)
                if i.target is not None and not f <= i.target < e: mask[a - f + i.size - 4:a - f + i.size] = b'\0\0\0\0'
            for t, (n, tk, _) in F['tabs'].items():
                if tk == 'jump': mask[t - f:t - f + 4 * n] = b'\0' * 4 * n
            if F.get('lib') and s.hasrel:
                for r in m.relocs_in(f, e): mask[r - f:r - f + 4] = b'\0' * 4
            for a, i in C.items():
                for o, n in i.var: near[a - f + o:a - f + o + n] = b'\0' * n
            for t, (n, tk, _) in F['tabs'].items(): near[t - f:] = b''
            mn = [i.mnem for i in C.values()]; A = sorted(C); ops = b[:3]
            simd = 'sse' if any(re.match(r'(mov[ahlu]+ps|movss|\w+ps$|\w+ss$|prefetch|sfence|movntps|cvt|shufps)', x) for x in mn) else 'mmx' if any(re.match(r'(p(add|sub|mul|and|or|xor|unpck|ack|sll|srl|sra|madd|cmp|sadbw|avg|shuf|max|min)|movd|movq|emms)', x) for x in mn) else ''
            if any(re.match(r'(pf|pi2f|pf2i|femms)', x) for x in mn): simd = '3dnow'
            odd = sorted(set(mn) & {'pushal', 'popal', 'rdtsc', 'cpuid', 'bswap', 'loop', 'loope', 'loopne', 'pushfd', 'popfd', 'xlatb', 'jecxz', 'rcl', 'rcr', 'lodsd', 'lodsb', 'cmpxchg', 'xadd', 'shld', 'shrd', 'bsr', 'bsf', 'adc'})
            lib = F.get('lib')
            r = dict(m=s.key, rva=hex(f), size=e - f, code=F['code_end'] - f, kind=k, why=sorted(s.starts[f]), n=len(C),
                     mh=hashlib.sha1(bytes(mask)).hexdigest()[:16], fh=hashlib.sha1(b).hexdigest()[:16], nh=hashlib.sha1(bytes(near)).hexdigest()[:12])
            if exp[f]: r['exports'] = exp[f]
            if lib: r['lib'] = f"{lib['lib']}:{lib['member']}"; nm = [n for a, n in lib['names'] if int(a, 16) == f]; r.update({'libname': nm[0]} if nm else {})
            elif s.libat and s.key in ('prism3d', 'dukenukemmp', 'granny', 'ogg') and f >= s.libstart() and k not in ('eh_funclet', 'eh_handler'): r['lib'] = 'residual'
            elif k == 'import_thunk': r['lib'] = 'import'
            elif (s.key, r['mh']) in ATTR: r['lib'] = ATTR[s.key, r['mh']]
            if k in ('import_thunk',) or len(C) == 1 and C[f].ptrs and C[f].ptrs[0][1] in m.imports and C[f].kind == 'jmpi': r['import'] = '!'.join(m.imports[C[f].ptrs[0][1]])
            if F['callees']: r['callees'] = [hex(x) for x in F['callees']]
            if callers[f]: r['callers'] = len(callers[f])
            if st: r['strings'] = [hex(x) for x in sorted(st)]
            if gl: r['globals'] = [hex(x) for x in sorted(gl)]
            if im: r['imports'] = sorted('!'.join(m.imports[x]) for x in im)
            if F['tabs']: r['switch'] = [[hex(t), n, tk] for t, (n, tk, _) in sorted(F['tabs'].items())]
            if f in s.ehparent: r['eh'] = hex(s.ehparent[f][1])
            if ops == b'\x55\x8b\xec': r['fp'] = 1
            nf = sum(x[0] == 'f' for x in mn)
            if nf: r['x87'] = nf
            if simd: r['simd'] = simd
            if odd: r['odd'] = odd
            if F['out'] or F['bad']: r['suspect'] = [F['out'], F['bad']]
            out.append(r)
        s.table_rows = out
        return out

    def libstart(s):
        """first rva of the contiguous library tail (static CRT/MFC block)"""
        if not hasattr(s, '_ls'):
            tot = 0; best = s.hi; L = sorted(s.libat)
            for i, (r, e, _) in enumerate(L):
                if sum(e2 - r2 for r2, e2, _ in L[i:]) > 0.93 * (s.hi - r): best = r; break
            s._ls = best
        return s._ls

    def strings(s):
        out = {}
        for n in ('.rdata', '.data'):
            if n not in s.m.sections: continue
            va, vs, rs = s.m.sections[n]
            for r in re.finditer(rb'[\t\n\r\x20-\x7e\x80-\xff]{3,}\0', s.m.img[va:va + min(vs, rs)]): out[va + r.start()] = r[0][:-1].decode('latin1')
            for r in re.finditer(rb'(?<=\0)[\x20-\x7e]{1,2}\0', s.m.img[va:va + min(vs, rs)]): out.setdefault(va + r.start(), r[0][:-1].decode('latin1'))
        return out

    # ---- byte accounting
    def bytes(s):
        """every .text byte in exactly one category"""
        m = s.m; n = s.hi - s.lo; c = [None] * n; K = collections.Counter()
        def put(a, e, k):
            for x in range(a - s.lo, e - s.lo):
                assert c[x] is None, (s.key, hex(x + s.lo), c[x], k); c[x] = k
        for F, r in zip(s.funcs, s.table_rows):
            cat = {'function': 'function', 'empty': 'function'}.get(F['kind'], F['kind'])
            if r.get('lib') == 'residual': cat = 'library_residual'
            elif F['kind'] == 'import_thunk': cat = 'import_thunk'
            elif r.get('lib'): cat = 'library' if F.get('lib') else 'library_unproven'
            p = F['rva']; t = sorted((b, b + n0 * (4 if k == 'jump' else 1), k) for b, (n0, k, _) in F['tabs'].items())
            marks = bytearray(F['end'] - F['rva'])
            for a, i in F['code'].items(): marks[a - p:a - p + i.size] = b'\1' * i.size
            for b, e, k in t:
                for x in range(b - p, min(e, F['end']) - p):
                    if not marks[x]: marks[x] = 2 if k == 'jump' else 3
            fill = bytearray(len(marks))
            for r0 in re.finditer(b'\0+', bytes(marks)):
                if FILL.fullmatch(m.img, p + r0.start(), p + r0.end()): fill[r0.start():r0.end()] = b'\1' * len(r0[0])
            for x, v in enumerate(marks):
                q = p + x; bt = m.img[q]
                if cat.startswith('library'): k = cat if v in (1, 0) else cat if cat == 'library_unproven' else 'library_table'
                else: k = cat if v == 1 else 'pad_inside' if v == 0 and fill[x] else 'jump_table' if v == 2 else 'switch_index' if v == 3 else 'pad_inside' if bt in (0x90, 0xcc) else 'unreached_in_function'
                c[q - s.lo] = k
        x = 0
        while x < n:
            if c[x] is not None: x += 1; continue
            y = x
            while y < n and c[y] is None: y += 1
            g = m.img[s.lo + x:s.lo + y]; z = 0
            fl = FILL.fullmatch(g)
            for z0, bt in enumerate(g): c[x + z0] = 'pad_0x90' if bt == 0x90 else 'pad_0xcc' if bt == 0xcc else 'pad_multibyte' if fl else 'data_in_code' if len(g) > 16 and all(b2 in b'\t\r\n' or 32 <= b2 < 127 for b2 in g) else 'unknown'
            if y == n and not any(g): c[x:y] = ['pad_zero_tail'] * (y - x)
            x = y
        K.update(c); assert sum(K.values()) == n and None not in K
        s.unknown = [(s.lo + r.start(), r.end() - r.start()) for r in re.finditer(b'\1+', bytes(1 if k in ('unknown', 'unreached_in_function') else 0 for k in c))]
        return dict(sorted(K.items()))


def build(key, lib=True):
    s = Census(key, lib); s.rejected = set(); s.discover(); s.rows(); return s


def job(key):
    s = build(key); b = s.bytes()
    return key, s.table_rows, b, dict(s.notes), [(hex(a), hex(b), n) for a, b, n in s.conflicts], [(hex(a), n) for a, n in s.unknown], len(s.funcinfo), len(s.init), len(s.ehparent)


def functions(key=None):
    d = json.loads((DB / 'functions.json').read_text())['functions']
    return [r for r in d if key in (None, r['m'])]


def main():
    if '--score' in sys.argv: return score()
    with Pool(17) as p: res = p.map(job, sorted(MODULES, key=lambda k: -image(k).size), chunksize=1)
    res.sort(key=lambda r: MODULES.index(r[0]))
    with open(DB / 'functions.json', 'w', newline='\n') as f:
        f.write('{"build": "' + BUILD + '", "note": "tools/census.py. size = COMDAT extent without filler (code+tables), code = up to tables, mh = sha1 with relocations and outside rel32 zeroed, fh = plain sha1, nh = near-duplicate hash (all displacements and immediates zeroed), lib: LIB:member | residual (inside static library block, not byte-proven) | import",\n"functions": [\n')
        f.write(',\n'.join(json.dumps(r) for _, rows, *_ in res for r in rows) + '\n]}\n')
    B = {k: dict(text=image(k).text[1] - image(k).text[0], categories=b, unknown_ranges=u, conflicts=c, funcinfo=fi, static_inits=ni, eh_functions=ne, notes=no) for k, rows, b, no, c, u, fi, ni, ne in res}
    (DB / 'bytes.json').write_text('{\n' + ',\n'.join(f'"{k}": {json.dumps(v)}' for k, v in B.items()) + '\n}\n', newline='\n')
    for k, rows, b, no, c, u, fi, ni, ne in res:
        own = [r for r in rows if 'lib' not in r]
        print(f'{k:12} text {B[k]["text"]:8} own funcs {len(own):5} bytes {sum(r["size"] for r in own):8} lib {b.get("library", 0) + b.get("library_residual", 0) + b.get("library_table", 0) + b.get("library_unproven", 0):7} unknown {b.get("unknown", 0):5} unreached {b.get("unreached_in_function", 0):5} conflicts {len(c):3}', dict(collections.Counter(r['kind'] for r in own)), no)


def pmd_truth():
    """pmd.dll FPO records {rva: size}, COFF function symbols {rva: name}"""
    m = image('pmd'); d = m.data; fpo = {}
    for e in m.pe.DIRECTORY_ENTRY_DEBUG:
        if e.struct.Type == 3:
            for k in range(e.struct.SizeOfData // 16):
                a, n = struct.unpack_from('<II', d, e.struct.PointerToRawData + 16 * k); fpo[a] = n
    p, n = m.pe.FILE_HEADER.PointerToSymbolTable, m.pe.FILE_HEADER.NumberOfSymbols; st = p + 18 * n; k = 0; sym = {}
    while k < n:
        q = p + 18 * k; raw = d[q:q + 8]; o = struct.unpack_from('<I', raw, 4)[0]
        nm = d[st + o:d.index(b'\0', st + o)].decode('latin1') if raw[:4] == b'\0\0\0\0' else raw.rstrip(b'\0').decode('latin1')
        v, sec, ty, cl, aux = struct.unpack_from('<IhHBB', d, q + 8)
        if sec == 1 and ty == 0x20: sym.setdefault(v, []).append(nm)
        k += 1 + aux
    return fpo, sym


def blind(key):
    s = Census(key, False); s.bind = {}; s.rejected = set(); s.discover(); return s


def score():
    fpo, sym = pmd_truth(); s = blind('pmd'); F = {f['rva']: f for f in s.funcs}
    print(f'pmd blind: truth starts {len(sym)} found {len(F)} correct {len(sym.keys() & F.keys())} missed {[hex(x) for x in sym.keys() - F.keys()]} extra {[hex(x) for x in F.keys() - sym.keys()]}')
    both = fpo.keys() & F.keys(); bad = [(hex(a), fpo[a], F[a]['end'] - a, F[a]['code_end'] - a) for a in sorted(both) if fpo[a] not in (F[a]['end'] - a, F[a]['code_end'] - a)]
    print(f'pmd FPO extents {len(fpo)}: compared {len(both)} equal {len(both) - len(bad)} different {bad[:20]}')
    print(f'   FPO size = extent with tables {sum(fpo[a] == F[a]["end"] - a for a in both)}, = code only {sum(fpo[a] == F[a]["code_end"] - a for a in both)}, functions with tables {sum(bool(F[a]["tabs"]) for a in both)}')
    L = json.loads((DB / 'library.json').read_text())['sections']
    for key in ('prism3d', 'dukenukemmp', 'ogg', 'granny'):
        s = blind(key); got = {f['rva']: f for f in s.funcs}; truth = {}; ok = set(); inlib = []
        for r in L:
            if r['module'] != key or not r['code'] or (r['compid'] or 0) >> 16 not in (10, 11, 48, 49): continue
            a = int(r['rva'], 16); inlib.append((a, a + r['size'])); nm = sorted({int(x, 16) for x, _ in r['names']} | ({a} if r['section'] == '.text$x' else set()))
            for x, y in zip(nm, nm[1:] + [a + r['size']]): truth[x] = y
        rng = lambda x: any(a <= x < b for a, b in inlib)
        g = {x for x in got if rng(x)}; hit = truth.keys() & g
        code_ok = sum(1 for x in hit if got[x]['end'] == truth[x] or FILL.fullmatch(s.m.img, got[x]['end'], truth[x]))
        miss = sorted(truth.keys() - g); ex = sorted(g - truth.keys())
        print(f'{key} blind vs proven library C/C++ functions: truth {len(truth)} hit {len(hit)} recall {len(hit) / len(truth):.4f} extra {len(ex)} precision {len(hit) / max(1, len(g)):.4f} extents equal {code_ok} missed {[hex(x) for x in miss[:12]]} extra {[(hex(x), sorted(s.starts[x])) for x in ex[:12]]}')


def families():
    """duplicate and near-duplicate families of own functions; writes build/workers/CENSUS/families.json"""
    R = [r for r in functions() if 'lib' not in r and r['m'] in FIRST_PARTY and r['kind'] not in ('eh_handler', 'eh_funclet', 'import_thunk')]
    out = {}
    for key in ('mh', 'nh'):
        G = collections.defaultdict(list)
        for r in R: G[r[key]].append(r)
        g = sorted((v for v in G.values() if len(v) > 1), key=lambda v: -(len(v) - 1) * v[0]['size'])
        print(f'{key}: {len(R)} functions, {len(G)} distinct; {len(g)} families cover {sum(map(len, g))} functions {sum(r["size"] for v in g for r in v)} bytes, redundant bytes {sum(r["size"] for v in g for r in v[1:])}; across modules {sum(len({r["m"] for r in v}) > 1 for v in g)}')
        out[key] = [dict(count=len(v), size=v[0]['size'], kinds=dict(collections.Counter(r['kind'] for r in v)), modules=dict(collections.Counter(r['m'] for r in v)), members=[r['m'] + ':' + r['rva'] for r in v]) for v in g]
        for f in out[key][:25]: print('  ', {k: v if k != 'members' else v[:3] for k, v in f.items()})
    (ROOT / f'build/workers/CENSUS/families_{BUILD}.json').write_text('{' + ',\n'.join(f'"{k}": [\n' + ',\n'.join(map(json.dumps, v)) + ']' for k, v in out.items()) + '}')


def reconcile():
    """agreement with the independent catalogs of D:/Prog/dukemp_recomp (function discovery of the static recompiler)"""
    assert BUILD == 'cd', 'the recompiler lifted the CD build: --build=cd'; W = Path('D:/Prog/dukemp_recomp/work'); tot = collections.Counter()
    for k in MODULES:
        p = {'p3shared': W / 'analysis/p3shared-functions.json', 'prism3d': W / 'analysis/prism3d-functions.json'}.get(k, W / f'startup-modules/{k}/functions.json')
        if not p.exists(): continue
        m = image(k); d = json.loads(p.read_text()); T = {f['address'] - m.base: f for f in (d['functions'] if isinstance(d, dict) else d)}
        O = {int(r['rva'], 16): r for r in functions(k)}; S = sorted(O); c = collections.Counter(); ex = {}
        for a in sorted(T):
            if a in O:
                e = T[a]['end'] - m.base; r = O[a]; c['same start'] += 1
                c['same start, ' + ('same end' if e in (a + r['size'], a + r['code']) or FILL.fullmatch(m.img, a + r['code'], e) and e <= a + r['size'] + 16 else 'their extent longer' if e > a + r['size'] else 'their extent shorter')] += 1; continue
            j = bisect.bisect_right(S, a) - 1; f = S[j]; r = O[f]
            w = 'theirs: in filler' if a >= f + r['size'] else 'theirs: in switch table' if any(int(t, 16) <= a < int(t, 16) + n * (4 if q == 'jump' else 1) for t, n, q in r.get('switch', [])) else \
                'theirs: inner label of library asm/SEH block' if 'lib' in r else 'theirs: filler at a function tail' if FILL.match(m.img, a) else 'theirs: inner label (catch block, shared exit, split branch)'
            c[w] += 1; ex.setdefault(w, hex(a))
        for a in O.keys() - T.keys(): w = 'ours only: ' + O[a]['kind']; c[w] += 1; ex.setdefault(w, hex(a))
        tot.update(c); print(f'{k:11} theirs {len(T)} ours {len(O)}', {w: (n, ex[w]) if w in ex else n for w, n in sorted(c.items())})
    print('total', dict(sorted(tot.items())))


if __name__ == '__main__': reconcile() if '--reconcile' in sys.argv else families() if '--families' in sys.argv else main()
