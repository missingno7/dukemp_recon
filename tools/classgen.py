"""Recovery of game classes of duke_base from the original code plus db/classes.json, db/vtables.json, db/evalues.json records.

  python -I tools/classgen.py --dump RVA CLASS      show the translation of one function

It wrote src/duke_base/classes and src/include/game/gen (commit cf5a406). Those files are now ordinary source, corrected by hand, so it no longer writes them.

Every function is read as a small symbolic program (no loops) and written back as C++ over the class layout; the strict comparator
decides. Names: engine members, functions and slots from CodeView/exports; properties from their record strings; pins from the string
given to regp(); everything called field_*, vf_*, sub_* or def_*/enum_* is ours. Functions that do not match are left out and listed.
"""
import itertools, time, json, re, struct, sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from odis import MD
import capstone.x86 as X
import cc, evgen, match
from coff import Obj
from demangle import decl, parse
from evgen import F, M, cstring, flt
from pelib import ROOT

INC = ROOT / 'src/include'; OUT = ROOT / 'src/duke_base/classes'; GEN = INC / 'game/gen'
FLAGS = ['-GX']


CRT = {'rand': ('int', ''), 'sprintf': ('int', 'char *, const char *, ...'), '_stricmp': ('int', 'const char *, const char *'), 'atoi': ('int', 'const char *'), 'atof': ('double', 'const char *'),
       'strncpy': ('char *', 'char *, const char *, unsigned int'), '_strlwr': ('char *', 'char *'), 'strchr': ('char *', 'const char *, int'), 'strstr': ('char *', 'const char *, const char *'),
       '_strnicmp': ('int', 'const char *, const char *, unsigned int'), 'strtok': ('char *', 'char *, const char *'), 'free': ('void', 'void *'), 'malloc': ('void *', 'unsigned int')}


class No(Exception): pass                                                          # construct outside the translator's reach


# ---------------------------------------------------------------- types
PRIMS = {'char': 1, 'signed char': 1, 'unsigned char': 1, 'bool': 1, 'short': 2, 'unsigned short': 2, 'int': 4, 'unsigned int': 4, 'long': 4, 'unsigned long': 4,
         'float': 4, 'double': 8, 'void': 0, '__int64': 8, 'unsigned __int64': 8}
VEC = {'vec2_t': 2, 'vec3_t': 3, 'vec4_t': 4, 'quat_t': 4}


class Cls:
    def __init__(s, name, base=None): s.name, s.base, s.size, s.members, s.slots, s.engine = name, base, None, {}, {}, True


def split(t):
    """'char name[64]' -> (type, name, dims)"""
    m = re.match(r'(.*?[\s*&])(\w+)((?:\[\d+\])*)$', t.strip())
    return (m[1].strip(), m[2], [int(x) for x in re.findall(r'\d+', m[3])]) if m else None


HELD = {int(x['rva'], 16) for x in json.loads((ROOT / 'config/heldout.json').read_text())['functions'] if x['m'] == 'duke_base'}     # never read


PLAIN = {0x1869dc: ('game_module_t', 'game_module')}                                # objects without virtual functions behind a global pointer (names ours)


# STRONG: the areas test type_user & 0x100 of the argument and then call slots 146/147 and set 0x10fa, which of the classes with that flag
# only actor_player (149 slots, 0x1120 bytes) has; 0xe7060 returns the entity with the same flag
SLOTARG = {('class_1379c8', 110): ['entity_t *'], ('class_1379c8', 111): ['actor_player_e *']}
RETURNS = {0xe7060: 'actor_player_e *'}


class World:
    def __init__(s):
        s.cls, s.enum, s.api, s.typedef = {}, {}, {}, {}
        for p in sorted((INC / 'p3').glob('p3_*.h')): s.headers(p.read_text())
        for c in s.cls.values():                                                    # layout known from code, not from debug information
            if c.size is None and c.members and not c.loose:
                e = 0
                for o, (t, _, d) in c.members.items():
                    z = s.sizeof(t) or 4
                    for x in d: z *= x
                    e = max(e, o + z)
                c.size = e + 3 & ~3
        s.home = {}; common = (INC / 'game/game.h').read_text()
        for p in [*sorted((INC / 'p3').glob('if_*.h')), INC / 'game/api.h']:
            k = set(s.api); s.ifaces(p.read_text())
            if f'p3/{p.name}' not in common and p.parent.name == 'p3': s.home.update({n: f'p3/{p.name}' for n in set(s.api) - k})
        s.names = {r: n for n, (r, e) in match.known('duke_base').items() if not re.match(r'\?(sub_|new_)', n)}
        s.ftol = 0x11d966; s.km, s.kh, s.returned, s.kc = {}, {}, {}, {}; s.pins = {}; s.helpers = {}; s.game()

    def headers(s, t):
        cur, depth = None, 0
        for l in t.splitlines():
            m = re.match(r'(?:class|struct) (\w+)(?: : public (\w+))? \{(?:.*size (0x[0-9a-f]+))?', l)
            if m:
                cur = s.cls[m[1]] = Cls(m[1], m[2]); cur.size = int(m[3], 16) if m[3] else None; cur.loose = 'layout unknown' in l; continue
            m = re.match(r'enum (\w+) \{', l)
            if m: cur = s.enum[m[1]] = {}; v = 0; continue
            if l.startswith('}'): cur = None; continue
            if isinstance(cur, dict):
                m = re.match(r'\s+(\w+)(?: = (-?\w+))?,', l)
                if m: v = int(m[2], 0) if m[2] else v; cur[v] = m[1]; v += 1
            elif cur is not None:
                m = re.match(r'    (?:P3_API )?([^()]*?);  // (0x[0-9a-f]+)$', l)
                if m and split(m[1]): cur.members.setdefault(int(m[2], 16), split(m[1]))
                m = re.search(r'P3_API virtual (.*?)(?:;| \{.*\})  // vslot (\d+)', l) or re.search(r'    virtual (.*?);  // vslot (\d+)', l)
                if m: cur.slots[int(m[2])] = m[1]

    def ifaces(s, t):
        for m in re.finditer(r'P3_IF\((.*?), (\w+), \((.*?)\)\);', t):
            s.api[m[2]] = (m[1].strip().replace('uchar_or_bool', 'bool'), args_of(m[3]))

    def game(s):
        rows = [r for r in json.loads((ROOT / 'db/classes.json').read_text())['rows']]; s.rows = {r['id']: r for r in rows}
        for r in rows:
            for k in ('ctor', 'dtor'):
                r['has_' + k] = bool(r[k]) and k not in r.get('implicit', [])
                if not str(r[k]).startswith('0x'): r[k] = None; r['has_' + k] = False
        vt = {r['vtable']: r for r in json.loads((ROOT / 'db/vtables.json').read_text())['rows']}
        s.rec, s.vals = evgen.collect(); ch, _ = evgen.chains(s.rec); s.chain = {}; s.root_cls = {}
        cnt = defaultdict(int)
        for last, c, p, n in ch: cnt[(n[0] + '_e' if n[0][:6] != 'class_' else n[0]) if n else f'class_{last:x}'] += 1
        for last, c, p, n in ch:
            k = (n[0] + '_e' if n[0][:6] != 'class_' else n[0]) if n else f'class_{last:x}'
            s.root_cls[last] = k + (f'_{last:x}' if cnt[k] > 1 else ''); s.chain[s.root_cls[last]] = (last, c, p, n)
        s.evcls = {b: s.root_cls[last] for last, c, p, n in ch for b in c}
        s.idname = {}; used = set(s.root_cls.values()) | set(s.cls)
        for r in rows:                                                              # class names: engine as exported, game as in evgen.py
            if not r['id'].startswith('duke_base:'): s.idname[r['id']] = r['name']; continue
            e = r.get('evalue_root'); b = s.rows.get(r['base']); e = int(e[10:], 16) if e and e.startswith('duke_base:') and not (b and b.get('evalue_root') == e) else None
            if e in s.root_cls and s.root_cls[e] not in s.idname.values(): s.idname[r['id']] = s.root_cls[e]
        for r in rows:
            if r['id'] in s.idname: continue
            n = re.sub(r'\W', '_', r['name'] or ''); n = ('_' + n if n[:1].isdigit() else n) + '_e' if n else 'class_' + r['id'][12:]
            if n in used or n in s.idname.values(): n += '_' + r['id'][12:]
            s.idname[r['id']] = n
        s.own, s.meth, s.vtab, s.id = {}, {}, {}, {}
        for i, r in s.rows.items():
            n = s.idname[i]; s.id[n] = i
            if not i.startswith('duke_base:'):
                if n in s.cls and vt.get(i): s.vtab[n] = {x[0]: x[1] for x in vt[i]['slots']}
                continue
            c = s.cls[n] = Cls(n, s.idname.get(r['base'])); c.engine = False; c.size = int(r['size'], 16) if r['size'] else None; c.loose = False
            c.vt = int(i[10:], 16); c.raw = {}; c.pure = set(); c.row = r; c.n = vt[i]['n'] if i in vt else 0; c.over = {x[0]: int(x[1], 16) for x in vt[i]['slots']} if i in vt else {}
        for c in [c for c in s.cls.values() if not c.engine]:                       # void init() { base::init(); } compiles to the same jmp as an import thunk, but is aligned
            for k in range(c.n):
                a = M.u32(c.vt + 4 * k) - M.base; b = s.cls.get(c.base); c.raw[k] = a
                if k not in c.over and M.read(a, 2) == b'\xff\x25' and a % 16 == 0 and M.read(a + 6, 2) == b'\x90\x90' and b and (b.engine or M.u32(b.vt + 4 * k) - M.base != a): c.over[k] = a
        for c in [c for c in s.cls.values() if not c.engine]:
            for k, a in c.over.items(): s.meth.setdefault(a, []).append((c.name, k))
            for k in ('ctor', 'dtor', 'scalar_deleting_dtor'):
                if c.row[k] and (k != 'scalar_deleting_dtor'): s.meth.setdefault(int(c.row[k], 16), []).append((c.name, k))

    # ---- functions that are neither slots nor constructors
    def plain(s):
        s.cls['entity_proc_t'] = Cls('entity_proc_t', 'vprocess_t')                  # game/game.h
        for n, _ in PLAIN.values():
            c = s.cls[n] = Cls(n); c.engine, c.size, c.row, c.over, c.pure, c.n, c.start, c.props, c.vt = False, 0x10000, {}, {}, set(), 0, 0, {}, 0
        s.cls['game_module_t'].members[0xc] = ('vprocess_t *', 'process', [])

    def helper(s, t):
        if t in s.helpers: return s.helpers[t]
        if t in HELD: s.helpers[t] = None; return None
        s.helpers[t] = None; I = list(MD.disasm(M.read(t, F[t]['size']), t)); q = [i for i in I if i.mnemonic == 'ret']
        J = [k for k, i in enumerate(I) if i.mnemonic == 'jmp' and not (i.op_str.startswith('0x') and t <= int(i.op_str, 16) < t + F[t]['size'])]
        if not q and (not J or any(not re.match(r'0x|dword ptr \[0x', I[k].op_str) for k in J)): return None
        this = False
        for i in I:
            rd, wr = i.regs_access(); n = {MD_reg(x) for x in rd}
            if 'ecx' in n or 'cl' in n and i.mnemonic != 'call': this = not (i.mnemonic == 'push' and i.op_str == 'ecx' and i.address == t and False); break
            if {'ecx', 'cl', 'cx'} & {MD_reg(x) for x in wr} or i.mnemonic == 'call': break
        if I[0].mnemonic == 'push' and I[0].op_str == 'ecx':                        # a local, not a use of ecx
            this = False
            for i in I[1:]:
                rd, wr = i.regs_access()
                if 'ecx' in {MD_reg(x) for x in rd}: this = True; break
                if {'ecx', 'cl', 'cx'} & {MD_reg(x) for x in wr} or i.mnemonic == 'call': break
        if q: pop = q[-1].operands[0].imm if q[-1].operands else 0
        elif I[J[-1]].op_str.startswith('0x'):
            z = int(I[J[-1]].op_str, 16); z = [j for j in MD.disasm(M.read(z, F[z]['size']), z) if j.mnemonic == 'ret'] if z in F else []; pop = z[-1].operands[0].imm if z and z[-1].operands else 0
        else: pop = callee_pop(I, J[-1])
        this = this or pop > 0; h = Helper(t, this, pop // 4)                       # callee pops: a member function, even if it never looks at this
        if not this or pop == 0: 
            n = argwords(I)
            if n is None or this and n: return None
            h.nargs = n
        h.params = [[None, f'a{k + 1}'] for k in range(h.nargs)]; s.helpers[t] = h
        if t in s.kh and len(s.kh[t][1]) == h.nargs:
            for q_, x in zip(h.params, s.kh[t][1]): q_[0] = x if x and x[-1] in '*&' and x != 'void *' else None
        try: f = Fun(s, t, 'object_e' if this else None, 'method'); r = returns(f)
        except No: r = None
        z = [i for i in I if i.mnemonic[0] == 'f' and i.mnemonic[:3] not in ('fst', 'fco', 'fnst')]; last = next((i for i in reversed(I[:I.index(q[-1])] if q else []) if i.mnemonic not in ('pop', 'add', 'mov', 'nop')), None)
        h.ret = 'float' if last is not None and last.mnemonic[0] == 'f' and last.mnemonic[:3] not in ('fst', 'fco', 'fns') else r or 'void'
        if h.ret == 'void': h.ret = s.returned.get(t, 'void')
        if t in RETURNS: h.ret = RETURNS[t]
        elif t in s.kh and s.kh[t][0][-1] == '*': h.ret = s.kh[t][0]
        return h

    # ---- hierarchy
    def bases(s, n):
        while n: yield s.cls[n]; n = s.cls[n].base if s.cls[n].base in s.cls else None
    def isa(s, a, b): return a in s.cls and any(x.name == b for x in s.bases(a))
    def slot(s, n, k):
        """declaration of virtual slot k and the class that introduces it"""
        for c in s.bases(n):
            if k in c.slots: return c.slots[k], c.name
        return None, None
    def slot_rva(s, n, k):
        for c in s.bases(n):
            if not c.engine and k in c.over: return c.over[k]
    def sizeof(s, t):
        t = t.replace('const ', '').strip()
        if t[-1:] == '*': return 4
        if t in PRIMS: return PRIMS[t]
        if t in s.enum: return 4
        return s.cls[t].size if t in s.cls and s.cls[t].size else 4 if t == 'dstring_t' else 0
    def start(s, n):
        """first own offset of a class: size of the base, or of the last base with a known layout"""
        for c in s.bases(s.cls[n].base):
            if c.engine and not c.loose or not c.engine: return c.size or 0
        return 4


def args_of(t):
    if t.strip() in ('', 'void'): return []
    out, d, cur = [], 0, ''
    for ch in t:
        if ch == ',' and not d: out.append(cur.strip()); cur = ''; continue
        d += ch in '(<'; d -= ch in ')>'; cur += ch
    return out + [cur.strip()]


def sig(d):
    """'bool ray_test(const vec3_t &, int)' -> (ret, name, args)"""
    m = re.match(r'(.*?)([~\w]+)\((.*)\)\s*(?:const)?$', d); return m[1].strip(), m[2], args_of(m[3])


# ---------------------------------------------------------------- symbolic execution
REG32 = ['eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp']
SUB = {'al': 'eax', 'cl': 'ecx', 'dl': 'edx', 'bl': 'ebx', 'ax': 'eax', 'cx': 'ecx', 'dx': 'edx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp', 'ah': None, 'ch': None, 'dh': None, 'bh': None}
JCC = {'je': '==', 'jne': '!=', 'jl': '<', 'jge': '>=', 'jle': '<=', 'jg': '>', 'jb': 'u<', 'jae': 'u>=', 'jbe': 'u<=', 'ja': 'u>', 'js': '<', 'jns': '>='}
NEG = {'==': '!=', '!=': '==', '<': '>=', '>=': '<', '<=': '>', '>': '<='}
FTEST = {(1, 'jne'): '<', (1, 'je'): '!<', (0x41, 'jne'): '<=', (0x41, 'je'): '>', (0x40, 'jne'): '==', (0x40, 'je'): '!=', (5, 'jp'): '!<', (5, 'jnp'): '<', (0x44, 'jp'): '!=', (0x44, 'jnp'): '==',
         (0x41, 'jp'): '!<=', (0x41, 'jnp'): '<=', (5, 'jne'): '<', (5, 'je'): '!<'}


class Helper:
    def __init__(s, rva, this, n): s.rva, s.this, s.nargs, s.name, s.callers, s.ret, s.args, s.cls, s.fun, s.home, s.params = rva, this, n, f'sub_{rva:x}', set(), 'void', [], None, None, None, []


MENU = [x for x in range(0x159000, 0x17f360, 4) if M.u32(x) - M.base == 0x159e80]      # the header object main_menu_command of every translation unit
def weapon_header(a):
    """does the data of the translation unit that holds address a start with the weapon state names?"""
    k = [x for x in MENU if x <= a]
    return bool(k) and M.cstr(M.u32(k[-1] - 4) - M.base) == 'WPS_attacking' if k and 0x159000 < M.u32(k[-1] - 4) - M.base < 0x17f360 else False


def argwords(I):
    """stack words a function reads above its return address"""
    at = {i.address: k for k, i in enumerate(I)}; todo = [(0, 0)]; seen = {}; top = 0
    while todo:
        k, d = todo.pop()
        while k < len(I):
            if k in seen: break
            seen[k] = d; i = I[k]; o = i.operands
            for x in o:
                if x.type == X.X86_OP_MEM and MD_reg(x.mem.base) == 'esp' and x.mem.disp + d >= 4 and not x.mem.index: top = max(top, (x.mem.disp + d) // 4)
                if x.type == X.X86_OP_MEM and MD_reg(x.mem.base) == 'ebp' and any(j.mnemonic == 'mov' and j.op_str == 'ebp, esp' for j in I[:3]): return None
            if i.mnemonic == 'push': d -= 4
            elif i.mnemonic == 'pop': d += 4
            elif i.mnemonic in ('add', 'sub') and i.op_str.startswith('esp,'): d += o[1].imm if i.mnemonic == 'add' else -o[1].imm
            elif i.mnemonic == 'call':
                if o[0].type == X.X86_OP_IMM and o[0].imm in F:
                    q = [j for j in MD.disasm(M.read(o[0].imm, F[o[0].imm]['size']), o[0].imm) if j.mnemonic == 'ret']; d += q[-1].operands[0].imm if q and q[-1].operands else 0
                else: d += callee_pop(I, k)
            elif i.mnemonic == 'ret': break
            if i.mnemonic[0] == 'j' and i.op_str.startswith('0x'):
                t = at.get(int(i.op_str, 16))
                if t is not None: todo.append((t, d))
                if i.mnemonic == 'jmp': break
            k += 1
    return top


def callee_pop(I, k):
    o = I[k].operands[0]; a = None
    if o.type == X.X86_OP_MEM and not o.mem.base: a = o.mem.disp - M.base
    elif o.type == X.X86_OP_REG:
        for j in reversed(I[:k]):
            if j.mnemonic == 'mov' and j.operands[0].type == X.X86_OP_REG and j.operands[0].reg == o.reg: a = j.operands[1].mem.disp - M.base if j.operands[1].type == X.X86_OP_MEM and not j.operands[1].mem.base else None; break
    n = M.imports.get(a, ('', ''))[1]
    if n[:1] != '?' or '@@' not in n: return 0
    try: t = parse(n)['type']
    except Exception: return 0
    if t[0] != 'func' or t[1] not in ('__thiscall', '__stdcall'): return 0
    return sum(8 if x == ('prim', 'double') else 0 if x == ('prim', 'void') else 4 for x in t[3])


class Ld:                                                                          # a load: identity matters (one instruction = one object)
    def __init__(s, base, off, size, t, kind='u'): s.base, s.off, s.size, s.t, s.kind, s.where, s.let = base, off, size, t, kind, None, None
class Res:                                                                         # result of a call statement
    def __init__(s, ret): s.ret, s.let, s.call, s.helper = ret, None, None, None
class Var:
    def __init__(s, name, t): s.name, s.t, s.dim, s.byte = name, t, 0, False


class Phi:                                                                         # value that depends on the path taken through an if statement
    def __init__(s, node, T, E, a, b, t): s.node, s.T, s.E, s.a, s.b, s.t, s.let = node, T, E, a, b, t, None


class St:                                                                          # machine state
    def __init__(s): s.r, s.s, s.esp, s.fp, s.fl = {}, {}, 0, [], None
    def copy(s):
        n = St(); n.r, n.s, n.esp, n.fp, n.fl = dict(s.r), dict(s.s), s.esp, list(s.fp), s.fl; return n
    def set(s, n): s.__dict__.update(n.copy().__dict__)


class Fun:
    """Translation of one function to statements."""
    def __init__(s, w, rva, cls, role, ret=None, params=()):
        s.w, s.rva, s.cls, s.role, s.ret, s.params = w, rva, cls, role, ret, list(params)
        f = F[rva]; s.size = f['size']; s.ins = list(MD.disasm(M.read(rva, s.size), rva)); s.at = {i.address: k for k, i in enumerate(s.ins)}
        s.time = 0; s.nvar = 0; s.mctor, s.mdtor, s.vt = [], [], 0; s.fields = []; s.locals = {}; s.popped = 0; s.put = {}; s.uses = set(); s.variant = frozenset(); s.vtt = 0
        s.leaders()

    def leaders(s):
        L = {s.rva}; s.succ = {}
        for i in s.ins:
            if i.mnemonic[0] == 'j':
                if not i.op_str.startswith('0x'): continue
                t = int(i.op_str, 16)
                if t in s.at:
                    L.add(t)
                    if t <= i.address: raise No('loop')
                L.add(i.address + i.size)
            elif i.mnemonic == 'ret': L.add(i.address + i.size)
        L = sorted(x for x in L if x in s.at); s.blocks = {}
        for a, b in zip(L, L[1:] + [None]):
            I = s.ins[s.at[a]:s.at[b] if b else None]; s.blocks[a] = I; z = I[-1]
            t = int(z.op_str, 16) if z.mnemonic[0] == 'j' and z.op_str.startswith('0x') else None
            if z.mnemonic == 'jmp': s.succ[a] = [t] if t in s.at else []
            elif z.mnemonic[0] == 'j': s.succ[a] = [b, t]
            elif z.mnemonic == 'ret': s.succ[a] = []
            else: s.succ[a] = [b] if b else []
        for a in s.blocks:                                                          # code after the last return: jump tables or padding
            if None in s.succ[a]: s.succ[a] = [x for x in s.succ[a] if x]
        s.preds = defaultdict(int)
        for q in s.succ.values():
            for x in q: s.preds[x] += 1
        s.pd = {}
        for a in sorted(s.blocks, reverse=True):
            q = [s.pd[x] for x in s.succ[a] if x in s.pd]; s.pd[a] = {a} | (set.intersection(*q) if q else set())

    def run(s):
        st = St(); st.r = {k: ('saved', k) for k in ('ebx', 'esi', 'edi', 'ebp')}; st.r['ecx'] = 'this' if s.cls else ('undef',)
        s.pvars = [Var(p[1], p[0]) for p in s.params]
        for k, v in enumerate(s.pvars): st.s[4 + 4 * k] = v
        s.body = []; s.block(s.rva, st, s.body, None); return s.body

    # ---- values
    def reg(s, st, n):
        if n == 'esp': return ('sl', st.esp)
        if n in REG32:
            v = st.r.get(n)
            if v is None: s.used(st, n)
            return v
        b = SUB.get(n)
        if n in ('ah', 'dh', 'ch', 'bh') and n not in st.r:
            v = st.r.get('e' + n[0] + 'x')
            if v is None: raise No(f'undefined {n}')
            return ('hi', v)
        if b is None: raise No(n)
        v = st.r.get(n, st.r.get(b))
        if v is None: s.used(st, n)
        if n not in st.r and isinstance(v, int): return v & (0xff if n[-1] == 'l' else 0xffff)
        return v if n in st.r else ('lo', v, 1 if n[-1] == 'l' else 2)
    def used(s, st, n):
        """a register that only a function declared void can have set: the declaration is wrong (noted for the next pass)"""
        v = st.r.get('void')
        if v and n in ('eax', 'al'): s.w.returned[v] = max(s.w.returned.get(v, ''), 'int' if n == 'eax' else 'bool')
        raise No(f'undefined {n}')
    def setreg(s, st, n, v):
        if n in ('eax', 'al', 'ax'): st.r.pop('ah_', None)
        if n in REG32:
            for k, b in SUB.items():
                if b == n: st.r.pop(k, None)
            st.r[n] = v
        else:
            b = SUB[n]
            if b is None: raise No(n)
            z = st.r.get(b); st.r[n] = v; st.r[b] = ('zx', v) if z == 0 or isinstance(z, tuple) and z[0] == 'zx' else ('part', v)
    def ea(s, st, o):
        """memory operand -> ('sl', offset) | (base expression, offset)"""
        m = o.mem; b = MD_reg(m.base); i = MD_reg(m.index); d = m.disp
        if b == 'esp' and not i: return ('sl', st.esp + d)
        if m.segment: return ('fs', d)
        if i:
            if b is None: raise No('indexed global')
            return (('add', s.reg(st, b), ('mul', s.reg(st, i), m.scale) if m.scale > 1 else s.reg(st, i)), d)
        if b is None: return (None, (d & 0xffffffff) - M.base)
        v = s.reg(st, b)
        if isinstance(v, tuple) and v[0] == 'sl': return ('sl', v[1] + d)
        if isinstance(v, tuple) and v[0] == 'at': return (v[1], v[2] + d)
        if isinstance(v, tuple) and v[0] == 'ga': return (None, v[1] + d)
        return (v, d)
    def load(s, st, o, out, kind='u'):
        b, d = s.ea(st, o); n = o.size
        if b == 'fs': return ('fs',)
        if b == 'sl':
            v = st.s.get(d)
            if v is None: raise No(f'stack load {d}')
            if isinstance(v, tuple) and v[0] == 'mem': return s.var(d, n, kind)
            if isinstance(v, Var) and v.t is None and kind == 'f': v.t = 'float'
            if isinstance(v, Var) and n == 1: v.byte = True
            return v
        if b is None and d in M.imports: return ('imp', M.imports[d][1])
        l = Ld(b, d, n, s.time, kind); l.where = (out, len(out)); s.note(l); return l
    def note(s, l): s.fields.append(l)
    def var(s, d, n, kind):
        v = s.locals.get(d)
        if v is None:
            s.nvar += 1; v = s.locals[d] = Var(f'v{s.nvar}', {1: 'char', 2: 'short', 4: 'float' if kind == 'f' else 'int'}.get(n, 'char'))
        elif kind == 'f': v.t = 'float'
        return v
    def value(s, st, o, out, i=None):
        if o.type == X.X86_OP_REG: return s.reg(st, MD_reg(o.reg))
        if o.type == X.X86_OP_IMM:
            v = o.imm & 0xffffffff
            if i is not None and any(i.address <= r < i.address + i.size for r in s.relocs(i)): return ('ga', v - M.base)
            return v - (1 << 32) if v >> 31 else v
        return s.load(st, o, out)
    def relocs(s, i): return M.relocs_in(i.address, i.address + i.size)
    def bump(s): s.time += 1; return s.time
    def store(s, st, o, v, out, kind='u'):
        b, d = s.ea(st, o)
        if b == 'fs': return
        if b == 'sl':
            if not same(st.s.get(d), v): s.put[d] = (out, len(out), s.bump())
            st.s[d] = v; return
        if b == 'this' and isinstance(v, tuple) and v[0] == 'ga' and M.section_of(v[1]) == '.rdata' and d == 0:
            s.vt += 1; s.vtt = s.bump()
            if s.w.cls[s.cls].vt != v[1]: raise No('foreign vtable stored')
            return
        l = Ld(b, d, o.size, s.bump(), kind); s.note(l); out.append(['set', l, v, s.time])

    # ---- control flow
    def block(s, a, st, out, stop):
        while a is not None and a != stop:
            nxt = s.succ[a]; I = s.blocks[a]
            for k, i in enumerate(I):
                if i.mnemonic[0] == 'j' or i.mnemonic == 'ret': break
                s.step(i, st, out)
            else:
                a = nxt[0] if nxt else None; continue
            if i.mnemonic == 'ret':
                if st.esp != 0: raise No(f'unbalanced stack {st.esp}')
                s.popped = i.operands[0].imm if i.operands else 0; out.append(['ret', s.retval(st), s.bump()]); return
            if i.mnemonic == 'jmp':
                if nxt: a = nxt[0]; continue
                s.call(i, st, out, tail=True); out.append(['ret', s.retval(st), s.bump()]); return
            c = neg(s.cond(st, i.mnemonic)); f, t = nxt                               # c: condition of the fall-through path
            c, f, t, s1, s2 = s.region(a, c, f, t, st)
            m = [x for x in s.pd[f] & s.pd[t]]; j = min(m) if m else None
            if j is not None and all(x.mnemonic in ('pop', 'add', 'ret', 'mov', 'xor', 'fstp') and not (x.mnemonic == 'mov' and x.operands[0].type == X.X86_OP_MEM and not x.operands[0].mem.segment) for x in s.blocks[j]) and s.blocks[j][-1].mnemonic == 'ret': j = None
            T, E = [], []; s.bump(); node = ['if', c, T, E, s.time]; out.append(node)
            s1.fl = s2.fl = None
            s.block(f, s1, T, j); s.block(t, s2, E, j)
            if j is None: return
            if ends(T): st.set(s2)
            elif ends(E): st.set(s1)
            else:
                if s1.esp != s2.esp or len(s1.fp) != len(s2.fp): raise No('stack differs at join')
                st.set(s1); ph = {}
                def join(x, y):
                    if same(x, y): return x
                    if x is None or y is None: return None
                    for (u, v), p in ph.items():
                        if u is x and v is y: return p
                    p = ph[x, y] = Phi(node, T, E, x, y, s.time); return p
                for k in set(s1.r) | set(s2.r): st.r[k] = join(s1.r.get(k), s2.r.get(k))
                for k in set(s1.s) | set(s2.s): st.s[k] = join(s1.s.get(k), s2.s.get(k))
                st.r = {k: v for k, v in st.r.items() if v is not None}; st.s = {k: v for k, v in st.s.items() if v is not None}
                st.fp = [join(x, y) for x, y in zip(s1.fp, s2.fp)]
            a = j
    def region(s, a, c, f, t, st):
        """further tests that belong to the same condition: blocks without statements, entered only from the region, that leave it to two places"""
        T = {a: (c, f, t)}; IN = {f: st.copy(), t: st.copy()} if f != t else {}; best = None; todo = True
        like = lambda x, y: same(x, y) or isinstance(x, Ld) and isinstance(y, Ld) and (x.off, x.size) == (y.off, y.size) and like(x.base, y.base)
        def meet(x, y):
            for k in list(x.r):
                if not like(x.r[k], y.r.get(k)): del x.r[k]
            return x
        while todo and len(T) < 12:
            todo = False
            for b in sorted({y for z in T.values() for y in z[1:]} - set(T)):
                if len(s.succ[b]) != 2 or s.preds[b] != sum((z[1] == b) + (z[2] == b) for z in T.values()): continue
                q = IN[b].copy(); tmp = []; e0, r0 = q.esp, len(q.fp)
                try:
                    for x in s.blocks[b][:-1]: s.step(x, q, tmp)
                    if tmp or q.esp != e0 or len(q.fp) != r0: continue
                    d = neg(s.cond(q, s.blocks[b][-1].mnemonic))
                except No: continue
                T[b] = (d, *s.succ[b]); todo = True
                for y in s.succ[b]: IN[y] = meet(IN[y], q) if y in IN else q.copy()
                X = sorted({y for z in T.values() for y in z[1:]} - set(T))
                if len(X) == 2:
                    e = s.boolean(a, T, *X)
                    if e: best = (e, X[0], X[1], IN[X[0]].copy(), IN[X[1]].copy())
                break
        if not best: return c, f, t, st.copy(), st.copy()
        return best

    def boolean(s, b, T, X, Y, memo=None):
        """condition under which the tests T lead from b to X instead of Y"""
        if b == X: return 1
        if b == Y: return 0
        c, f, t = T[b]; p, q = s.boolean(f, T, X, Y), s.boolean(t, T, X, Y)
        if p is None or q is None: return None
        def tail(p, q):                                                             # p == (r ? 1 : q) or (r ? 0 : q)
            if isinstance(p, tuple) and p[0] == '||' and same(p[2], q): return p[1], 1
            if isinstance(p, tuple) and p[0] == '&&' and same(p[2], q): return p[1], 0
        if p == 1 and q == 0: return c
        if p == 0 and q == 1: return neg(c)
        if p == 1: return ('||', c, q)
        if q == 0: return ('&&', c, p)
        if p == 0: return ('&&', neg(c), q)
        if q == 1: return ('||', neg(c), p)
        r = tail(p, q)
        if r: return ('||', ('&&', c, r[0]), q) if r[1] else ('&&', ('||', neg(c), r[0]), q)
        r = tail(q, p)
        if r: return ('||', ('&&', neg(c), r[0]), p) if r[1] else ('&&', ('||', c, r[0]), p)

    def retval(s, st):
        if s.ret in (None, 'void') or s.role in ('ctor', 'dtor'): return None
        if s.ret in ('float', 'double'): return st.fp[-1] if st.fp else None
        if s.w.sizeof(s.ret) == 1 and s.ret[-1:] != '*':
            return s.reg(st, 'al')
        return s.reg(st, 'eax')
    def cond(s, st, j):
        f = st.fl
        if f is None: raise No('flags')
        if f[0] == 'ftest':
            c = FTEST.get((f[3], j))
            if c is None: raise No(f'fp condition {f[3]:#x} {j}')
            return ('not', ('cmp', c[1:], f[1], f[2])) if c[0] == '!' and c != '!=' else ('cmp', c, f[1], f[2])
        if j not in JCC: raise No(j)
        o = JCC[j]
        if f[0] == 'and': return ('cmp', o, ('and', f[1], f[2]), 0)
        return ('cmp', o, f[1], f[2])

    # ---- instructions
    def step(s, i, st, out):
        m, o = i.mnemonic, i.operands
        if m == 'nop': return
        if m == 'push':
            v = s.value(st, o[0], out, i); st.esp -= 4; st.s[st.esp] = v; return
        if m == 'pop':
            v = st.s.get(st.esp); st.esp += 4; s.setreg(st, MD_reg(o[0].reg), v if v is not None else ('saved',)); return
        if m in ('add', 'sub') and o[0].type == X.X86_OP_REG and MD_reg(o[0].reg) == 'esp':
            st.esp += o[1].imm if m == 'add' else -o[1].imm; return
        if m == 'mov':
            v = s.value(st, o[1], out, i)
            if o[0].type == X.X86_OP_REG: s.setreg(st, MD_reg(o[0].reg), v)
            else: s.store(st, o[0], v, out)
            return
        if m in ('movsx', 'movzx'):
            v = s.load(st, o[1], out, 's' if m == 'movsx' else 'u') if o[1].type == X.X86_OP_MEM else s.value(st, o[1], out, i)
            s.setreg(st, MD_reg(o[0].reg), v if isinstance(v, (Ld, Var, int)) else (m, v, o[1].size)); return
        if m == 'lea':
            b, d = s.ea(st, o[1]); s.setreg(st, MD_reg(o[0].reg), ('sl', d) if b == 'sl' else ('at', b, d) if b is not None else ('ga', d)); return
        if m in ('xor', 'sub') and all(x.type == X.X86_OP_REG for x in o) and o[0].reg == o[1].reg: s.setreg(st, MD_reg(o[0].reg), 0); return
        if m == 'or' and o[1].type == X.X86_OP_IMM and o[1].imm & 0xffffffff == 0xffffffff and o[0].type == X.X86_OP_REG: s.setreg(st, MD_reg(o[0].reg), -1); return
        if m in ('add', 'sub', 'and', 'or', 'xor', 'imul', 'shl', 'sar', 'shr'):
            if len(o) == 3: a, b = s.value(st, o[1], out), s.value(st, o[2], out, i)
            else: a, b = s.value(st, o[0], out), s.value(st, o[1], out, i)
            if m == 'add' and isinstance(b, int) and isp(a): v = ('at', a[1], a[2] + b) if isinstance(a, tuple) and a[0] == 'at' else ('at', a, b) if a == 'this' else ('add', a, b)
            else: v = (m, a, b)
            if o[0].type == X.X86_OP_REG: s.setreg(st, MD_reg(o[0].reg), v); st.fl = ('cmp', v, 0)
            else: s.store(st, o[0], v, out); st.fl = ('cmp', v, 0)
            return
        if m in ('inc', 'dec', 'neg', 'not'):
            a = s.value(st, o[0], out); v = (m, a) if m in ('neg', 'not') else ('add' if m == 'inc' else 'sub', a, 1)
            if o[0].type == X.X86_OP_REG: s.setreg(st, MD_reg(o[0].reg), v)
            else: s.store(st, o[0], v, out)
            st.fl = ('cmp', v, 0); return
        if m == 'test':
            if o[0].type == X.X86_OP_REG and MD_reg(o[0].reg) == 'ah' and st.r.get('ah_'):
                st.fl = ('ftest', *st.r['ah_'], o[1].imm); return
            a, b = s.value(st, o[0], out), s.value(st, o[1], out, i)
            if isinstance(a, tuple) and a[0] == 'hi' and isinstance(b, int): a, b = a[1], (b & 0xff) << 8
            st.fl = ('cmp', a, 0) if o[0].type == o[1].type == X.X86_OP_REG and o[0].reg == o[1].reg else ('and', a, b); return
        if m == 'cmp': st.fl = ('cmp', s.value(st, o[0], out), s.value(st, o[1], out, i)); return
        if m[:3] == 'set' and 'j' + m[3:] in JCC:
            c = s.cond(st, 'j' + m[3:])
            if o[0].type == X.X86_OP_REG: s.setreg(st, MD_reg(o[0].reg), c)
            else: s.store(st, o[0], c, out)
            return
        if m == 'call': return s.call(i, st, out)
        if m[0] == 'f': return s.fpu(i, st, out)
        raise No(m)

    def fpu(s, i, st, out):
        m, o = i.mnemonic, i.operands; S = st.fp
        def mem(): return s.load(st, o[0], out, 'f' if o[0].size == 4 else 'd')
        def pop():
            if not S: raise No('fp stack')
            return S.pop()
        if m == 'fld':
            if o[0].type == X.X86_OP_REG: S.append(S[-1 - (o[0].reg - X.X86_REG_ST0)])
            else: S.append(mem())
        elif m == 'fild': S.append(('i2f', s.load(st, o[0], out)))
        elif m == 'fldz': S.append(0.0)
        elif m == 'fld1': S.append(1.0)
        elif m in ('fst', 'fstp'):
            v = S[-1] if S else pop()
            if o[0].type == X.X86_OP_REG:
                k = o[0].reg - X.X86_REG_ST0
                if m == 'fstp' and k: S[-1 - k] = v
            else: s.store(st, o[0], v, out, 'f' if o[0].size == 4 else 'd')
            if m == 'fstp': pop()
            elif o[0].type == X.X86_OP_MEM and isinstance(v, tuple):               # x = a - b; if (x < 0): the value stays on the stack
                b, d = s.ea(st, o[0])
                if b not in ('sl', 'fs'):
                    l = Ld(b, d, o[0].size, s.bump(), 'f'); l.where = (out, len(out)); s.note(l); S[-1] = l; q = st.r.get('fsw')
                    if q and q[0] is v: st.r['fsw'] = (l, q[1])
        elif m in ('fchs', 'fabs', 'fsqrt', 'fsin', 'fcos'): S.append((m, pop()))
        elif m in ('fadd', 'fsub', 'fsubr', 'fmul', 'fdiv', 'fdivr') and o[0].type == X.X86_OP_MEM:
            a, b = pop(), mem(); S.append((m[:4], b, a) if m[-1] == 'r' else (m[:4], a, b))
        elif m in ('faddp', 'fmulp', 'fsubp', 'fsubrp', 'fdivp', 'fdivrp'):
            a = pop(); b = pop(); k = m[:-1]; S.append((k[:4], a, b) if k[-1] == 'r' else (k[:4], b, a))
        elif m in ('fcomp', 'fcom') and o and o[0].type == X.X86_OP_MEM:
            a = S[-1]; st.fsw = (a, mem())
            if m == 'fcomp': pop()
            st.r['fsw'] = st.fsw
        elif m == 'fcompp': a = pop(); st.r['fsw'] = (a, pop())
        elif m == 'fxch':
            k = o[0].reg - X.X86_REG_ST0 if o and len(o) == 1 else o[1].reg - X.X86_REG_ST0 if o else 1
            if len(S) <= k: raise No('fxch')
            S[-1], S[-1 - k] = S[-1 - k], S[-1]
        elif m in ('fadd', 'fsub', 'fsubr', 'fmul', 'fdiv', 'fdivr') and o[0].type == X.X86_OP_REG:
            r = [x.reg - X.X86_REG_ST0 for x in o]; d, q = (0, r[0]) if len(r) == 1 else r
            if len(S) <= max(d, q): raise No('fp stack')
            a, b = S[-1 - d], S[-1 - q]; S[-1 - d] = (m[:4], b, a) if m[-1] == 'r' else (m[:4], a, b)
        elif m in ('fcomp', 'fcom'):
            k = o[0].reg - X.X86_REG_ST0 if o else 1; st.r['fsw'] = (S[-1], S[-1 - k])
            if m == 'fcomp': pop()
        elif m == 'fnstsw': st.r['ah_'] = st.r.get('fsw')
        else: raise No(m)

    def call(s, i, st, out, tail=False):
        o = i.operands[0]; v = None
        if o.type == X.X86_OP_IMM:
            t = o.imm
            if t == s.w.ftol: 
                v = ('f2i', st.fp.pop()); s.setreg(st, 'eax', v); return
            v = ('fn', t)
        elif o.type == X.X86_OP_REG: v = s.reg(st, MD_reg(o.reg))
        else: v = s.load(st, o, out)
        this = None; ret, args, cc_, name = None, None, 'cdecl', None
        if isinstance(v, tuple) and v[0] == 'imp':
            d = parse(v[1]) if v[1][0] == '?' else None
            if d is None:
                if v[1] not in CRT: raise No(f'import {v[1]}')
                ret, args = CRT[v[1]]; args = args_of(args); d = None; name = ('f', v[1], v[1])
            else:
                t = d['type']; args = [decl(x) for x in t[3]]; args = [] if args == ['void'] else args; ret = decl(t[2]) if t[2] else 'void'; cc_ = t[1].strip('_')
                if d.get('special') in ('ctor', 'dtor'): return s.special(d, st, out, args)
                name = ('m', d['scope'][-1], d['base'], v[1]) if cc_ == 'thiscall' else ('f', d['qual'], v[1])
        elif isinstance(v, tuple) and v[0] == 'fn':
            t = v[1]; mm = s.w.meth.get(t, [])
            if any(k in ('ctor', 'dtor') for _, k in mm): return s.special(dict(special=[k for _, k in mm][0], scope=[mm[0][0]], own=[c for c, _ in mm]), st, out, [])
            n = s.w.names.get(t)
            if mm: 
                q = [c for c, k in mm if s.w.isa(s.cls, c)] or [mm[0][0]]; k = [k for c, k in mm if c == q[0]][0]; dd, _ = s.w.slot(q[0], k)
                if dd is None or k == 2: raise No(f'direct call of slot {k}')
                ret, nm, args = sig(dd); cc_ = 'thiscall'; name = ('m', q[0], nm, None)
            elif n and '@' in n or t not in F or F[t].get('lib') or F[t]['kind'] not in ('function', 'empty'): raise No(f'internal {t:#x} {n or ""}')
            else:
                h = s.w.helper(t); 
                if h is None: raise No(f'internal {t:#x} without prototype')
                args = [''] * h.nargs; ret = h.ret; cc_ = 'thiscall' if h.this else 'cdecl'; name = ('m', None, h.name, h) if h.this else ('f', h.name, h)
                if h.this:
                    c = s.typeof(s.reg(st, 'ecx'))
                    if c is None and t in s.w.kc:                                   # the class is known from other calls
                        c = s.w.kc[t]; e = s.reg(st, 'ecx')
                        if isinstance(e, Ld) and s.typeof(e.base): s.w.km[s.typeof(e.base), e.off] = c
                        else: c = None
                    if c is None: raise No('helper on unknown object ' + s.tell(s.reg(st, 'ecx')))
                    h.callers.add((c, s.rva))
                else: h.callers.add((None, s.rva))
        elif isinstance(v, Ld) and v.base is None:
            n = s.w.names.get(v.off, '')
            if n[:1] == '_' and n[1:] in s.w.api: ret, args = s.w.api[n[1:]]; name = ('f', n[1:], n)
            else: raise No(f'pointer {n or hex(v.off)}')
        elif isinstance(v, Ld) and isinstance(v.base, Ld) and v.base.off == 0 or isinstance(v, Ld) and isinstance(v.base, tuple):
            t = v.base; this = s.reg(st, 'ecx'); c = s.typeof(this)
            if c is None: raise No('virtual call on unknown type ' + s.tell(this))
            dd, _ = s.w.slot(c, v.off // 4)
            if dd is None or v.off // 4 == 2: raise No(f'virtual slot {v.off // 4} of {c}')
            ret, nm, args = sig(dd); cc_ = 'thiscall'; name = ('m', c, nm, 'v')
        else: raise No('indirect call')
        if cc_ == 'thiscall': this = s.reg(st, 'ecx')
        elif cc_ not in ('cdecl', 'stdcall'): raise No(cc_)
        a, p = [], st.esp
        if tail: p += 4
        dots = args[-1:] == ['...'] 
        for t in args[:-1] if dots else args:
            n = max(4, s.w.sizeof(t)) if t[-1:] not in '*&' else 4
            if n not in (4, 8): raise No(f'argument {t} by value')
            a.append((s.stackarg(st, p, t, out), t)); p += n
        if dots:
            q = s.stackarg(st, st.esp + 4 * (len(a) - 1), '', out); fmt = M.cstr(q[1]) if isinstance(q, tuple) and q[0] == 'ga' else None
            if fmt is None: raise No('format')
            for c in re.findall(r'%[-+ #0-9.]*([a-zA-Z%])', fmt.decode('latin1') if isinstance(fmt, bytes) else fmt):
                if c == '%': continue
                t = 'double' if c in 'fge' else ''; a.append((s.stackarg(st, p, t, out), t)); p += 8 if t else 4
        if isinstance(name[-1], Helper): name[-1].args.append((s, [x for x, _ in a]))
        r = Res(ret); r.call = name; r.helper = name[-1] if isinstance(name[-1], Helper) else None; out.append(['call', name, this, a, r, s.bump()]); r.where = (out, len(out) - 1)
        if cc_ in ('thiscall', 'stdcall') and not tail: st.esp = p
        if tail and cc_ == 'thiscall': s.popped = p - st.esp - 4
        for k in ('eax', 'ecx', 'edx', 'void'): st.r.pop(k, None); [st.r.pop(z, None) for z, b in SUB.items() if b == k]
        if ret == 'void' and isinstance(name[-1], Helper): st.r['void'] = name[-1].rva
        elif ret == 'void' and name[0] == 'm' and name[1] in s.w.cls:                                    # the class that introduces the slot
            k = next((k for b in s.w.bases(name[1]) for k, d in b.slots.items() if sig(d)[1] == name[2]), None); b = [b for b in s.w.bases(name[1]) if k in b.slots]
            if b and not b[-1].engine: st.r['void'] = (b[-1].name, k)
        if ret in ('float', 'double'): st.fp.append(r)
        elif ret != 'void':
            s.setreg(st, 'eax', r)
            if s.w.sizeof(ret) == 1: st.r['al'] = r

    def tell(s, e):
        if isinstance(e, Ld): return f'[{s.tell(e.base) if e.base is not None else "global"}+{e.off:#x}]'
        if isinstance(e, Res): return 'result of ' + str(e.call[2] if e.call and e.call[0] == 'm' else e.call[1] if e.call else e.ret)
        if isinstance(e, Var): return f'{e.t} {e.name}'
        return str(e[0]) if isinstance(e, tuple) else s.cls or 'free' if e == 'this' else str(e)
    def typeof(s, e):
        """class a pointer expression points to, before the layout of game classes is complete"""
        if e == 'this': return s.cls
        if isinstance(e, Ld) and e.base is None and e.off in PLAIN: return PLAIN[e.off][0]
        if isinstance(e, Res): t = e.ret
        elif isinstance(e, Var): t = e.t
        elif isinstance(e, Ld) or isinstance(e, tuple) and e[0] == 'at':
            b, off = (e.base, e.off) if isinstance(e, Ld) else e[1:]; c = s.typeof(b) if b is not None else None
            if c is None: return None
            try:
                for n, t, d in Render(s.w, s, {}).chain(c, off):
                    if isinstance(e, Ld) and t[-1:] == '*' and not d: return t[:-1].strip()
                    if not isinstance(e, Ld) and t in s.w.cls and s.w.cls[t].slots: return t
            except No: pass
            if isinstance(e, Ld):
                for x in s.w.bases(c):
                    t = s.w.km.get((x.name, off))
                    if t: return t
            return 'pin_t' if not isinstance(e, Ld) and b == 'this' and off in s.w.pins.get(s.cls, ()) else None
        else: return None
        return t[:-1].strip() if t[-1:] == '*' and t[:-1].strip() in s.w.cls else None

    def stackarg(s, st, p, t, out):
        v = st.s.get(p)
        if v is None: raise No(f'argument at {p}')
        if t == 'double':
            h = st.s.get(p + 4)
            if isinstance(v, int) and isinstance(h, int): return struct.unpack('<d', struct.pack('<II', v & 0xffffffff, h & 0xffffffff))[0]
            if isinstance(v, Ld) and isinstance(h, Ld) and v.base is None and h.off == v.off + 4 and M.section_of(v.off) == '.rdata': return struct.unpack('<d', M.read(v.off, 8))[0]
            return v
        if isinstance(v, tuple) and v[0] == 'sl':
            d = v[1]; init = st.s.get(d)
            if p > d or t and t[-1] not in '*&': raise No('odd stack pointer')
            size = None
            q = st.s.get(p + 4)
            if t in ('void *', 'const void *') and isinstance(q, int): size = q
            elif t[:-1].strip().replace('const ', '') in PRIMS: size = PRIMS[t[:-1].strip().replace('const ', '')]
            buf = None
            if t in ('char *', 'const char *') and d < 0 and d not in s.locals and init is None:
                top = min([x for x in s.locals if x > d] + [0]); buf = top - d
            if size not in (1, 2, 4): raise No(f'local of {size} bytes for {t}')
            fresh = d not in s.locals; x = s.var(d, size, 'u')
            if buf and buf > 4: x.dim = buf
            if init is not None and not (isinstance(init, tuple) and init[0] in ('mem', 'saved')) and not (isinstance(init, Var) and d >= 4 and t[:5] != 'const'):
                P, q, tm = s.put.get(d, (out, len(out), s.bump()))
                if P is not out: raise No('local set on another path')
                P.insert(q, ['let' if fresh else 'put', x, init, tm])
                s.put = {k: (z, n + 1 if z is P and n > q else n, u) for k, (z, n, u) in s.put.items()}
            elif fresh: out.append(['let', x, None, s.bump()])
            st.s[d] = ('mem',); return ('ref', x)
        return v

    def special(s, d, st, out, args):
        this = s.reg(st, 'ecx'); k = d['special']; c = d['scope'][-1]
        if args or k == 'ctor' and s.role != 'ctor' or k == 'dtor' and s.role != 'dtor': raise No(f'{k} of {c}')
        off = 0 if this == 'this' else this[2] if isinstance(this, tuple) and this[0] == 'at' and this[1] == 'this' else None
        if off is None: raise No(f'{k} of a non-member')
        (s.mctor if k == 'ctor' else s.mdtor).append((off, c, s.time))
        for z in ('eax', 'ecx', 'edx'): st.r.pop(z, None)
        if k == 'ctor': s.setreg(st, 'eax', this)


def MD_reg(r): return MD.reg_name(r) if r else None
def isp(a): return a == 'this' or isinstance(a, tuple) and a[0] == 'at' or isinstance(a, Ld) and a.size == 4
def same(a, b): return a is b or type(a) == type(b) and isinstance(a, (int, str, float)) and a == b or isinstance(a, tuple) and isinstance(b, tuple) and len(a) == len(b) and all(same(x, y) for x, y in zip(a, b)) or \
    isinstance(a, Ld) and isinstance(b, Ld) and a.off == b.off and a.size == b.size and a.t == b.t and same(a.base, b.base)
def ends(L): return bool(L) and (L[-1][0] == 'ret' or L[-1][0] == 'if' and ends(L[-1][2]) and ends(L[-1][3]))
def neg(c):
    if c[0] == 'not': return c[1]
    if c[0] in ('&&', '||'): return ('||' if c[0] == '&&' else '&&', neg(c[1]), neg(c[2]))
    o = c[1]; u = 'u' if o[0] == 'u' else ''; return ('cmp', u + NEG[o[len(u):]], c[2], c[3])


# ---------------------------------------------------------------- statements -> C++
ENUMISH = re.compile(r'^\w+_t$')


def nodes(e):
    """loads, call results and variables inside an expression"""
    if isinstance(e, (Ld, Res, Var, Phi)): yield e
    if isinstance(e, Phi) and e.let is None: yield from nodes(e.node[1]); yield from nodes(e.a); yield from nodes(e.b)
    if isinstance(e, Ld): yield from nodes(e.base)
    elif isinstance(e, tuple):
        for x in e: yield from nodes(x)


def exprs(n):
    k = n[0]
    if k == 'set': return [n[1].base, n[2]]
    if k == 'call': return [n[2]] + [a for a, _ in n[3]] + ([n[1][4]] if len(n[1]) > 4 else [])
    if k in ('ret', 'if'): return [n[1]]
    if k in ('let', 'put'): return [n[2]]


def flat(L):
    for n in L:
        yield n
        if n[0] == 'if': yield from flat(n[2]); yield from flat(n[3])


class Render:
    def __init__(s, w, f, syms): s.w, s.f, s.syms, s.inl, s.strings = w, f, syms, {}, []

    # ---- types
    def etype(s, e):
        if e == 'this': return s.f.cls + ' *'
        if isinstance(e, Ld): return s.lval(e)[1]
        if isinstance(e, Res): return e.helper.ret if e.helper else e.ret
        if isinstance(e, Var): return e.t
        if isinstance(e, Phi): return e.let.t if e.let else s.etype(e.a) if not isinstance(e.a, int) else s.etype(e.b) if not isinstance(e.b, int) else 'bool' if s.logic(e) else 'int'
        if isinstance(e, float): return 'float'
        if isinstance(e, tuple):
            if e[0] in ('i2f', 'fadd', 'fsub', 'fmul', 'fdiv', 'fchs', 'fabs', 'fsqrt', 'fsin', 'fcos'): return 'float'
            if e[0] in ('cmp', '&&', '||', 'not'): return 'bool'
            if e[0] == 'at': c = s.members(e, None); return c[0][1] + ' *' if c else 'void *'
            if e[0] == 'ga': return 'evalue_def_t *' if e[1] in s.w.evcls else 'const char *'
            if e[0] in ('zx', 'part', 'movsx', 'movzx', 'lo'): return s.etype(e[1])
            if e[0] in ('add', 'sub', 'and', 'or', 'xor', 'shr', 'imul', 'shl'):
                t = s.etype(e[1]); return t if t[:8] == 'unsigned' or t[-1:] == '*' else 'int'
        return 'int'
    def cls_of(s, e):
        t = (s.etype(e) or '').replace('const ', '').strip()
        return t[:-1].strip() if t[-1:] in ('*', '&') and t[:-1].strip() in s.w.cls else None

    # ---- memory
    def find(s, c, off):
        """members covering an offset: (text, type, dims, rest)"""
        for b in s.w.bases(c):
            if b.members:
                k = [x for x in b.members if x <= off]
                if k:
                    k = max(k); t, n, d = b.members[k]; z = s.w.sizeof(t)
                    for x in d: z *= x
                    if off - k < max(z, 1): return n, t, d, off - k
        raise No(f'{c}+{off:#x} unknown')
    def chain(s, c, off, pre=''):
        """every (text, type, dims) that starts at the offset, outermost first"""
        n, t, d, r = s.find(c, off); n = pre + n
        while True:
            if r == 0: yield n, t, d
            if d:
                z = s.w.sizeof(t)
                for x in d[1:]: z *= x
                n += f'[{r // z}]'; r %= z; d = d[1:]; continue
            if t in VEC:
                if r % 4: raise No('vector offset')
                yield f'{n}[{r // 4}]', 'float', []; return
            if t in s.w.cls and s.w.cls[t].members:
                if r == 0 and 0 not in s.w.cls[t].members and not s.w.cls[t].base: return     # the vtable pointer
                yield from s.chain(t, r, n + '.'); return
            if r: raise No('inside a scalar')
            return
    def members(s, e, want):
        b, off = e[1], e[2]; c = s.cls_of(b)
        if not c: return []
        pre = '' if b == 'this' else s.ex(b) + '->'
        try: return list(s.chain(c, off, pre))
        except No: return []
    def lval(s, l, load=True):
        if l.base is None:
            if l.off in PLAIN: return PLAIN[l.off][1], PLAIN[l.off][0] + ' *'
            n = s.syms.get(l.off)
            if n: return n
            sec = M.section_of(l.off)
            if sec == '.rdata' and l.kind == 'f': return flt(M.u32(l.off)), 'float'
            if sec == '.rdata' and l.kind == 'd':
                v = struct.unpack('<d', M.read(l.off, 8))[0]; return repr(v), 'double'
            raise No(f'global {l.off:#x}')
        c = s.cls_of(l.base)
        if not c: raise No('load through unknown pointer ' + s.f.tell(l.base))
        pre = '' if l.base == 'this' else s.ex(l.base) + '->'
        for n, t, d in s.chain(c, l.off, pre):
            if not d and t not in s.w.cls and (s.w.sizeof(t) == l.size or l.size == 1 and t in ('bool', 'char')): return n, t
        for n, t, d in s.chain(c, l.off, pre):                                      # the low byte of a wider member
            if load and l.size == 1 and not d and t in ('int', 'unsigned int', 'long', 'unsigned long'): return n, t
        raise No(f'{c}+{l.off:#x} size {l.size}')

    # ---- expressions
    def const(s, v, want):
        w = (want or '').replace('const ', '').strip()
        if w in ('float', 'double'): return flt(v & 0xffffffff) if not isinstance(v, float) else repr(v) + 'f'
        if w == 'bool' and v in (0, 1): return 'true' if v else 'false'
        if w in s.w.enum: return s.w.enum[w].get(v) or f'({w}){v}'
        if w[-1:] == '*' and v: raise No('constant pointer')
        if isinstance(v, float): return repr(v) + 'f'
        if w[:8] == 'unsigned' and v < 0: return hex(v & {1: 0xff, 2: 0xffff}.get(s.w.sizeof(w), 0xffffffff))
        return hex(v) if v > 255 and bin(v).count('1') <= 4 and v % 10 else str(v)
    def ex(s, e, want=None):
        if isinstance(e, (int, float)): return s.const(e, want)
        t = s.raw(e, want); w = (want or '').strip()
        if w and w[-1] == '*' and 'void' not in w:
            h = s.etype(e); a, b = (x.replace('const ', '').rstrip('*& ') for x in (h, w))
            if a != b and not s.w.isa(a, b) and not (isinstance(e, tuple) and e[0] == 'at'): t = f'({w}){t}'
        if w in s.w.enum and s.etype(e) != w: t = f'({w}){t}'
        return t
    def raw(s, e, want):
        if e == 'this': return '*this' if want and want[-1] == '&' else 'this'
        if isinstance(e, Var): return e.name
        if isinstance(e, Ld):
            if e.let: return e.let.name
            return s.lval(e)[0]
        if isinstance(e, Phi):
            if e.let: return e.let.name
            c = s.logic(e)
            if c is None: raise No('path dependent value')
            return s.ex(c)
        if isinstance(e, Res):
            if e.let: return e.let.name
            if e in s.inl: return s.callx(s.inl[e])
            raise No('lost call result')
        if not isinstance(e, tuple): raise No(repr(e))
        k = e[0]
        if k == 'ref': return e[1].name if e[1].dim else '&' + e[1].name
        if k == 'at':
            b = (want or '').replace('const ', '').rstrip('*& ').strip(); ref = want and want[-1] == '&'
            if e[2] == 0 and s.cls_of(e[1]) and s.w.isa(s.cls_of(e[1]), b): return s.ex(e[1])
            c = s.members(e, want); q = [x for x in c if x[1] == b or s.w.isa(x[1], b)] or [x for x in c if b in ('void', '')] 
            if not q: raise No(f'address {e[2]:#x} as {want}')
            n, t, d = q[0]; return n if ref or d else '&' + n
        if k == 'ga':
            for r, c in s.w.evcls.items():
                if r == e[1]: n = 'evd_' + evgen.name(s.w.rec[r]); return f'&{n}' if c == s.f.cls else f'&{c}::{n}'
            if M.section_of(e[1]) in ('.data', '.rdata') and (want or 'char')[-1] in '*r':
                t = M.cstr(e[1]); 
                if all(9 <= ord(c) < 127 for c in t) and (t or M.img[e[1]] == 0) and len(t) < 400 and (t or 'char' in (want or '')): return cstring(t)
            raise No(f'address of global {e[1]:#x}')
        if k in ('zx', 'movsx', 'movzx'): return s.ex(e[1], want)
        if k == 'part':
            if want and s.w.sizeof(want) == 1: return s.ex(e[1], want)
            raise No('partial register')
        if k == 'lo': return s.ex(e[1], want) if want and s.w.sizeof(want) == e[2] else f'({"char" if e[2] == 1 else "short"}){s.ex(e[1])}'
        if k in ('&&', '||'): return f'({s.cond(e)})'
        if k == 'not': return f'!({s.raw(e[1], None)})'
        if k == 'cmp':
            o, a, b = e[1:]; u = o[0] == 'u'; o = o.lstrip('u'); t = s.etype(a)
            if isinstance(b, int) and b == 0 and o in ('==', '!=') and t not in s.w.enum and t != 'float': return ('!' if o == '==' else '') + s.ex(a)
            t2 = s.etype(b) if not isinstance(b, (int, float)) else t
            x, y = s.ex(a), s.ex(b, t if not isinstance(b, tuple) else None)
            if u and t[:8] != 'unsigned' and t[-1:] != '*' and t2[:8] != 'unsigned': x = f'(unsigned int){x}'
            if not u and o not in ('==', '!=') and t[:8] == 'unsigned': x = f'(int){x}'
            return f'({x} {o} {y})'
        if k == 'i2f': return f'(float){s.ex(e[1])}'
        if k == 'f2i': return f'(int)({s.ex(e[1])})'
        B = dict(add='+', sub='-', imul='*', mul='*', shl='<<', sar='>>', shr='>>', xor='^', fadd='+', fsub='-', fmul='*', fdiv='/')
        B.update({'and': '&', 'or': '|'})
        if k in B:
            f = 'float' if k[0] == 'f' else None; t = s.etype(e[1])
            if k in ('add', 'sub') and t[-1:] == '*': raise No('pointer arithmetic')
            return f'({s.ex(e[1], f)} {B[k]} {s.ex(e[2], f)})'
        if k == 'neg': return f'-{s.ex(e[1])}'
        if k == 'fchs': return f'-{s.ex(e[1])}'
        if k in ('fabs', 'fsqrt', 'fsin', 'fcos'): return f'(float){k[1:] if k != "fabs" else "fabs"}({s.ex(e[1])})'
        raise No(f'expression {k}')
    def callx(s, n):
        _, name, this, a, r, _ = n[:6]
        if isinstance(name[-1], Helper):
            a = [(x, p[0]) for (x, _), p in zip(a, name[-1].params)]; s.f.uses.add(name[-1])
            if name[0] == 'm':
                o = s.cls_of(this)
                if not s.w.isa(o, name[-1].cls) and not s.w.isa(name[-1].cls, o): raise No(f'helper of {name[-1].cls} on {o}')
                x = s.ex(this) if s.w.isa(o, name[-1].cls) else f'(({name[-1].cls} *){s.ex(this)})'; A = ', '.join(s.ex(x, t or None) for x, t in a)
                return f'{name[2]}({A})' if this == 'this' else f'{x[1:]}.{name[2]}({A})' if x[0] == '&' else f'{x}->{name[2]}({A})'
        A = ', '.join(s.ex(x, t or None) for x, t in a)
        if name[0] == 'f': return f'{name[1]}({A})'
        _, c, m, v = name; o = s.cls_of(this)
        if o is None and this != 'this': raise No('member call on unknown object')
        if this == 'this' or o == s.f.cls and this == 'this': return f'{m}({A})' if v == 'v' or not s.isvirt(c, m) else f'{c}::{m}({A})'
        if not s.w.isa(o, c): 
            t = this if not (isinstance(this, tuple) and this[0] == 'at') else None
            if t is not None: raise No(f'{o} is no {c}')
        x = s.ex(this, c + ' *'); 
        if v != 'v' and s.isvirt(c, m): m = f'{c}::{m}'
        return f'{x[1:]}.{m}({A})' if x[0] == '&' else f'{x}->{m}({A})'
    def isvirt(s, c, m): return any(re.search(r'\b' + re.escape(m) + r'\(', d) for b in s.w.bases(c) for d in b.slots.values()) or m in ('init', 'destroy')

    # ---- statements
    def prepare(s, L):
        for _ in range(20):
            A = list(flat(L)); n_ = defaultdict(int)
            for n in A:
                for e in exprs(n):
                    for x in nodes(e): n_[x] += 1
            x = next((x for x in n_ if isinstance(x, Phi) and not x.let and n_[x] > 1 and s.logic(x) is not None), None)
            if x is None: break
            g = s.logic(x); s.f.nvar += 1
            for P in [L] + [q for n in A if n[0] == 'if' for q in n[2:4]]:
                k = [k for k, n in enumerate(P) if n is x.node]
                if k: P.insert(k[0], ['let', Var(f'v{s.f.nvar}', 'int'), g, x.t]); x.let = P[k[0]][1]; break
            else: break
        A = list(flat(L)); eff = [(n[3] if n[0] == 'set' else n[5], n) for n in A if n[0] in ('set', 'call')]; use = defaultdict(list)
        T = lambda n: {'set': 3, 'call': 5, 'ret': 2, 'if': 4, 'let': 3, 'put': 3}[n[0]]
        for n in A:
            for e in exprs(n):
                for x in nodes(e): use[x].append(n)
        ins = []
        for x, U in use.items():
            if not isinstance(x, Ld) or x.base is None: continue
            for n in U:
                hit = [z for t, z in eff if x.t < t < n[T(n)] and (z[0] == 'call' and not (z[4] in [y for e in exprs(n) for y in nodes(e)] and len(use[z[4]]) == 1) or z[0] == 'set' and z[1].off == x.off and same(z[1].base, x.base))]
                if hit and not x.let: s.f.nvar += 1; x.let = Var(f'v{s.f.nvar}', None); ins.append(x)
        done = set()
        for x in [x for x in use if isinstance(x, Phi)]:
            if s.logic(x) is not None: continue
            s.f.nvar += 1; v = Var(f'v{s.f.nvar}', s.etype(x)); x.let = v; x.T.append(['put', v, x.a, x.t]); x.E.append(['put', v, x.b, x.t])
            for P in [L] + [q for n in A if n[0] == 'if' for q in n[2:4]]:
                k = [k for k, n in enumerate(P) if n is x.node]
                if k: P.insert(k[0], ['let', v, None, x.t]); break
        for P in [q for n in A if n[0] == 'if' for q in n[2:4]] + [L]:
            P[:] = [n for n in P if not (n[0] == 'if' and not n[2] and not n[3])]
        for P in [L] + [q for n in A if n[0] == 'if' for q in n[2:4]]:                # call results
            for k, n in enumerate(P):
                if n[0] != 'call' or n[4].ret == 'void': continue
                U = use[n[4]]
                if len(U) == 1 and k + 1 < len(P) and P[k + 1] is U[0]: s.inl[n[4]] = n; n.append('inline')
                elif U: s.f.nvar += 1; n[4].let = Var(f'v{s.f.nvar}', s.etype(n[4]))
        for x in sorted(ins, key=lambda x: -x.where[1]):
            P, k = x.where; v, x.let = x.let, None; v.t = s.lval(x)[1]; P.insert(k, ['let', v, s.lval(x)[0], x.t]); x.let = v
    def order(s, L):
        """statement order variants within runs of plain stores: 'load' = where the value is loaded, 'offset' = member order"""
        V = s.f.variant; R = []; k = 0
        simple = lambda n: n[0] == 'set' and n[1].base == 'this' and (isinstance(n[2], (int, float)) or isinstance(n[2], Ld) and n[2].base is None)
        if not V & {'load', 'offset'}: return L
        while k < len(L):
            q = k
            while q < len(L) and simple(L[q]): q += 1
            R += sorted(L[k:q], key=(lambda n: n[1].off) if 'offset' in V else lambda n: n[2].t if isinstance(n[2], Ld) else n[3]); k = q
            if k < len(L): R.append(L[k]); k += 1
        return R
    def switch(s, n):
        """if (x - a) { if (x - a - b) {...} else {...} } else {...}: how the compiler tests the cases of a switch"""
        def key(c, x=None, k=0):
            if isinstance(c, tuple) and c[0] == 'not': r = key(c[1]); return r and (r[0], r[1], not r[2])
            eq = True
            if isinstance(c, tuple) and c[0] == 'cmp' and c[1] in ('==', '!=') and c[3] == 0 and isinstance(c[3], int): eq = c[1] == '!='; c = c[2]
            if not (isinstance(c, tuple) and c[0] in ('sub', 'add') and isinstance(c[2], int)): return None
            while isinstance(c, tuple) and c[0] in ('sub', 'add') and isinstance(c[2], int): k += c[2] if c[0] == 'sub' else -c[2]; c = c[1]
            while isinstance(c, tuple) and c[0] in ('zx', 'movzx', 'movsx'): c = c[1]
            return (c, k, eq) if isinstance(c, (Var, Ld, Res)) else None
        r = key(n[1])
        if not r: return None
        x, C = r[0], []; cur = n
        while True:
            k = key(cur[1])
            if not k or not same(k[0], x): return None
            C.append((k[1], cur[3] if k[2] else cur[2])); rest = cur[2] if k[2] else cur[3]
            if len(rest) == 1 and rest[0][0] == 'if' and key(rest[0][1]) and same(key(rest[0][1])[0], x): cur = rest[0]; continue
            return (x, C, rest) if len(C) > 1 or C[0][0] else None
    def out(s, L, ind, last=True):
        R = []; p = '\t' * ind; L = s.order(L)
        for q, n in enumerate(L):
            end = last and q == len(L) - 1; k = n[0]
            if k == 'let': R.append(f'{p}{decl_(n[1].t, n[1].name)}' + (f'[{n[1].dim}]' if n[1].dim else '') + (f' = {n[2] if isinstance(n[2], str) and n[2] != "this" else s.cond(n[2]) if isinstance(n[2], tuple) and n[2][0] in ("&&", "||", "cmp") else s.ex(n[2], n[1].t)};' if n[2] is not None else ';'))
            elif k == 'put': R.append(f'{p}{n[1].name} = {s.ex(n[2], n[1].t)};')
            elif k == 'call':
                if len(n) > 6: continue
                R.append(p + (decl_(n[4].let.t, n[4].let.name) + ' = ' if n[4].let else '') + s.callx(n) + ';')
            elif k == 'set':
                l, t = s.lval(n[1], False); v = n[2]; o = None
                if isinstance(v, tuple) and v[0] in ('add', 'sub', 'and', 'or', 'xor', 'fadd', 'fsub', 'fmul', 'fdiv') and isinstance(v[1], Ld) and same(v[1].base, n[1].base) and v[1].off == n[1].off and not v[1].let:
                    o = dict(add='+', sub='-', xor='^', fadd='+', fsub='-', fmul='*', fdiv='/', **{'and': '&', 'or': '|'})[v[0]]
                    if v[2] == 1 and isinstance(v[2], int) and o in '+-': R.append(f'{p}{l}{o}{o};'); continue
                    R.append(f'{p}{l} {o}= {s.ex(v[2], t)};'); continue
                R.append(f'{p}{l} = {s.ex(v, t)};')
            elif k == 'ret':
                if n[1] is None or s.f.ret in (None, 'void'):
                    if not end: R.append(p + 'return;')
                else: R.append(f'{p}return {s.ex(n[1], s.f.ret)};')
            elif k == 'if' and s.switch(n):
                x, C, D = s.switch(n); R.append(f'{p}switch ({s.ex(x)}) {{')
                for v, b in sorted(C, key=lambda y: y[0]) + ([(None, D)] if D else []):
                    R.append(f'{p}case {v}:' if v is not None else f'{p}default:'); R += s.out(b, ind + 1, False)
                    if not ends(b): R.append(p + '\tbreak;')
                R.append(p + '}')
            elif k == 'if':
                c, a, b = n[1:4]
                while True:                                                         # if (a) { if (b) ... } without else reads as &&
                    if not b and len(a) == 1 and a[0][0] == 'if' and not a[0][3]:
                        c = ('&&', c, a[0][1]); a = a[0][2]; continue
                    break
                x, y = s.out(a, ind + 1, end and not b or end), s.out(b, ind + 1, end)
                if not x and y: c, x, y = neg(c) if c[0] in ('cmp', 'not') else ('not', c), y, x
                tail = []
                if 'tail' in s.f.variant and x and y:
                    while x and y and x[-1] == y[-1] and re.match(p + r'\t[^\t}].*;$', x[-1]): tail.insert(0, x.pop()[1:]); y.pop()
                    if not x: x, y, c = y, x, neg(c) if c[0] in ('cmp', 'not') else ('not', c)
                if x: t = s.cond(c); R.append(f'{p}if ({t}) {{'); R += x
                else: R += tail; continue
                if y: R += [p + '} else {'] + y
                R.append(p + '}'); R += tail
        return R
    def logic(s, p):
        """0/1 chosen by a condition: the value of a && b, a || b"""
        a, b = (s.logic(x) if isinstance(x, Phi) else x for x in (p.a, p.b))
        if a is None or b is None or p.T or p.E or any(not isinstance(x, int) and not (isinstance(x, tuple) and x[0] in ('cmp', '&&', '||', 'not')) for x in (a, b)): return None
        c = p.node[1]; k = lambda x: isinstance(x, int)
        if k(a) and k(b): return c if (a, b) == (1, 0) else neg(c) if (a, b) == (0, 1) else None
        if k(b) and b == 0: return ('&&', c, a)
        if k(b) and b == 1: return ('||', neg(c), a)
        if k(a) and a == 0: return ('&&', neg(c), b)
        if k(a) and a == 1: return ('||', c, b)
    def cond(s, c):
        if c[0] in ('&&', '||'):
            q = [s.cond(x) if x[0] not in ('&&', '||') or x[0] == c[0] else f'({s.cond(x)})' for x in c[1:]]; return f' {c[0]} '.join(q)
        t = s.ex(c); return t[1:-1] if t[0] == '(' and t[-1] == ')' and depth_ok(t[1:-1]) else t


def depth_ok(t):
    d = 0
    for ch in t:
        d += (ch == '(') - (ch == ')')
        if d < 0: return False
    return True


def decl_(t, n): return f'{t}{"" if t[-1] in "*&" else " "}{n}'


# ---------------------------------------------------------------- class layout and output
CPPKW = set('and or not xor register default switch new delete this class int float double bool char short long signed unsigned template operator union struct enum static const void if else for while do return goto break continue case volatile auto extern friend inline private public protected throw try catch using namespace typename virtual true false asm'.split())
ID = lambda n: (lambda k: k + '_' if k in CPPKW else k)(re.sub(r'\W', '_', n) if not n[:1].isdigit() else '_' + re.sub(r'\W', '_', n))


def evtype(w):
    ops = w[12][1][4:].split('_get')[0] if isinstance(w[12], tuple) else None
    if w[4] == 0 or ops is None: return None
    if ops == 'string': return 'char', [w[6]]
    if ops == 'dstring': return 'dstring_t', []
    if ops in ('point', 'rect'): return ('rect_t' if ops == 'rect' and w[4] == 12 else 'vec4_t' if w[6] == 16 else 'vec3_t'), []
    return {'bool': 'bool', 'int': 'int', 'u32': 'unsigned long', 'real': 'float'}[ops], []


def returns(f):
    """Does a function of unknown type leave a value?  True when the last write of eax before every return is not a call."""
    I = f.ins; last = None
    for i in I:
        if i.mnemonic in ('call',): last = None
        elif i.operands and i.operands[0].type == X.X86_OP_REG and MD_reg(i.operands[0].reg) in ('eax', 'al', 'ax') and i.mnemonic not in ('test', 'cmp', 'push', 'pop'): last = i
        elif last is not None and i.mnemonic not in ('pop', 'ret', 'add', 'nop'): last = None
        if i.mnemonic == 'ret': return 'bool' if last is not None and MD_reg(last.operands[0].reg) == 'al' else 'int' if last is not None else None


class Gen:
    def __init__(s, w):
        s.w = w; s.funs = defaultdict(dict); s.fail = {}; s.syms = {}; s.recs = {}; s.pins = {}; s.used = defaultdict(set); s.pruned = {}
        s.todo = [c for c in w.cls.values() if not c.engine and any(b.name == 'entity_base_t' for b in w.bases(c.name))]
        s.todo.sort(key=lambda c: (len(list(w.bases(c.name))), c.vt)); s.held = {(x['m'], int(x['rva'], 16)) for x in json.loads((ROOT / 'config/heldout.json').read_text())['functions']}

    # ---- pass 1: declarations of new slots, property records, translation
    def scan(s):
        w = s.w; new = []
        for c in s.todo:                                                            # slots a game class introduces
            b = w.cls[c.base]; n0 = b.n if not b.engine else w.rows[w.id[b.name]]['slots']
            for k in range(n0, c.n):
                if k in c.over and k not in c.slots:
                    a = c.over[k]; n = 0; r = None
                    if M.read(a, 2) == b'\xff\x25' and M.imports.get(M.u32(a + 2) - M.base, ('', ''))[1] == '_purecall': c.slots[k] = f'void vf_{k}()'; c.pure.add(k); del c.over[k]; continue
                    if a in HELD: a = next((d.over[k] for d in s.todo if w.isa(d.name, c.name) and k in d.over and d.over[k] not in HELD), None)
                    if a in F:
                        I = list(MD.disasm(M.read(a, F[a]['size']), a)); q = [i for i in I if i.mnemonic == 'ret']; n = q[-1].operands[0].imm // 4 if q and q[-1].operands else 0
                        try: f = Fun(w, a, c.name, 'method'); r = returns(f)
                        except No: r = None
                    c.slots[k] = f"{r or 'void'} vf_{k}({', '.join(f'int a{i + 1}' for i in range(n))})"; new.append((c, k, n))
        s.refine(new)
        for c in s.todo: s.records(c)
        for c in s.todo:
            for a, role, ret, name, args in s.functions(c):
                try:
                    if ('duke_base', a) in s.held: raise No('held out')
                    if a not in F: raise No('no function here')
                    f = Fun(w, a, c.name, role, ret, [(t, f'a{i + 1}') for i, t in enumerate(args)]); f.name, f.args = name, args; f.run(); s.funs[c.name][a, name] = f
                    if role != 'ctor' and f.popped != 4 * len(args): raise No(f'pops {f.popped}')
                except No as e: s.fail[c.name, name, a] = str(e); s.funs[c.name].pop((a, name), None)
                except (KeyError, IndexError, AttributeError, TypeError, ValueError) as e: s.fail[c.name, name, a] = 'internal ' + repr(e); s.funs[c.name].pop((a, name), None)

        s.help()

    def refine(s, new):
        """return and parameter types of slots the game introduces, from all overrides together"""
        w = s.w
        for c, k, n in new:
            R_, P = [], [[] for _ in range(n)]
            for d in s.todo:
                if k not in d.over or not w.isa(d.name, c.name) or d.over[k] not in F or ('duke_base', d.over[k]) in s.held: continue
                a = d.over[k]
                try: f = Fun(w, a, d.name, 'method', None, [(None, f'a{i + 1}') for i in range(n)])
                except No: continue
                R_.append('nothing' if f.ins and f.ins[0].mnemonic == 'ret' else returns(f))
                try: f.run()
                except (No, KeyError, IndexError, AttributeError, TypeError, ValueError): pass
                for i, v in enumerate(getattr(f, 'pvars', [])):
                    if v.t: P[i].append(v.t)
                    elif v.byte and not any(isinstance(z, tuple) and z[0] == 'and' and (z[1] is v or isinstance(z[1], tuple) and len(z[1]) > 1 and z[1][1] is v) for q in flat(f.body) for e in exprs(q) for z in nodes(e)): P[i].append('unsigned char' if any(j.mnemonic == 'movzx' and '[esp' in j.op_str for j in f.ins) else 'bool')
                    for q in flat(f.body) if getattr(f, 'body', None) else []:
                        if q[0] == 'call': P[i] += [t for e, t in q[3] if e is v and t and t[-1] in '*&' and t not in ('void *', 'const void *')]
                fr = [i for i in f.ins if i.mnemonic == 'ret']; j = f.ins[:f.ins.index(fr[-1])] if fr else []
                j = next((i for i in reversed(j) if i.mnemonic not in ('pop', 'add', 'mov', 'nop')), None)
                if j is not None and j.mnemonic in ('fld', 'fadd', 'fmul', 'fsub', 'fchs', 'fabs', 'fsqrt') : R_[-1] = 'float'
            v = [x for x in R_ if x and x != 'nothing']; r = 'void' if 'nothing' in R_ or not v else max(sorted(set(v)), key=v.count) if len(v) * 2 > len(R_) else 'void'
            if (c.name, k) in SLOTARG and len(A := SLOTARG[c.name, k]) == n: P = [[x] for x in A]
            if r == 'void': r = w.returned.get((c.name, k), r)
            A = [max(sorted(set(x)), key=x.count) if x else 'int' for x in P]
            c.slots[k] = f"{r} vf_{k}({', '.join(decl_(x, f'a{i + 1}') for i, x in enumerate(A))})"

    def common(s, L):
        L = list(L); b = [x.name for x in s.w.bases(L[0])]
        for n in L[1:]: k = {x.name for x in s.w.bases(n)}; b = [x for x in b if x in k]
        return next((x for x in b if not s.w.cls[x].engine), None)
    def near(s, h):
        """only called through engine pointers: the class whose constructor precedes the function (inferred by position)"""
        k = [(int(c.row['ctor'], 16), c.name) for c in s.todo if c.row['ctor'] and c.row['has_ctor'] and s.vt_in(c.name, int(c.row['ctor'], 16))]
        k = [x for x in k if x[0] <= h.rva]; return max(k)[1] if k and h.callers and all(s.w.cls[c].engine for c, _ in h.callers) else None

    def help(s):
        """helpers: class = nearest common base of all objects they are called on; translate until no new ones turn up"""
        w = s.w; done = {}
        for _ in range(12):
            new = [h for h in w.helpers.values() if h and (not h.this or h.callers) and done.get(h.rva) != ((s.common({c for c, _ in h.callers}) or s.near(h)) if h.this else '')]
            if not new: break
            for h in new:
                h.cls = (s.common({c for c, _ in h.callers}) or s.near(h)) if h.this else None; done[h.rva] = h.cls if h.this else ''; h.fun = None; key = (h.cls or 'free', h.name, h.rva); s.fail.pop(key, None)
                try:
                    if h.this and not h.cls: raise No('helper shared by unrelated classes')
                    if ('duke_base', h.rva) in s.held: raise No('held out')
                    f = Fun(w, h.rva, h.cls, 'method', h.ret, h.params); f.name, f.args, f.helper = h.name, None, h; f.run(); h.fun = f
                except No as e: s.fail[key] = str(e)
                except (KeyError, IndexError, AttributeError, TypeError, ValueError) as e: s.fail[key] = 'internal ' + repr(e)
        own = sorted((int(c.row[k], 16), c.name) for c in s.todo for k in ('ctor', 'scalar_deleting_dtor') if c.row[k] and s.vt_in_any(c, k))
        for h in w.helpers.values():
            if h and h.fun:
                c = h.cls if h.cls and h.cls not in {n for n, _ in PLAIN.values()} else max([x for x in own if x[0] <= h.rva] or own[:1])[1]
                h.home = c; s.funs[c][h.rva, h.name] = h.fun
    def vt_in_any(s, c, k): return s.vt_in(c.name, int(c.row[k], 16)) or k != 'ctor'

    def helper_types(s):
        w = s.w; H = [h for h in w.helpers.values() if h]
        for rnd in range(4):
            for h in H:
                for i, p in enumerate(h.params):
                    T = []
                    v = h.fun.pvars[i] if h.fun else None
                    if v is not None and v.t == 'float': p[0] = 'float'; continue
                    for f, A in h.args:
                        if i >= len(A): continue
                        e = A[i]
                        if isinstance(e, float): T.append('float'); continue
                        if isinstance(e, int): T.append('?0' if e == 0 else '?'); continue
                        try: T.append(Render(w, f, s.symbols(w.cls[f.cls]) if f.cls else {}).etype(e) or 'int')
                        except (No, TypeError, KeyError): pass
                    q = [x for x in T if x[0] != '?']; ptr = [x for x in q if x[-1] == '*']; r = [x[:-1].strip() + ' *' for x in q if x[-1] == '&']
                    if ptr or r:
                        ptr += r; k = {x.replace('const ', '') for x in ptr}
                        if len(k) == 1: ty = max(ptr, key=len)
                        else:
                            n = [x[:-1].strip() for x in k]; b = [x.name for x in w.bases(n[0]) if all(w.isa(y, x.name) for y in n)] if n[0] in w.cls else []
                            ty = b[0] + ' *' if b else 'void *'
                    elif 'float' in q: ty = 'float'
                    elif q and all(x in ('bool', 'char') for x in q): ty = q[0]
                    else: ty = next((x for x in q if x != 'int'), 'int')
                    p[0] = ty
                    if v is not None: v.t = ty
                if h.fun and h.ret in ('int', 'void'):
                    for n in flat(h.fun.body):
                        if n[0] == 'ret' and n[1] is not None and h.ret == 'int' and not isinstance(n[1], int):
                            try: ty = Render(w, h.fun, s.symbols(w.cls[h.home])).etype(n[1])
                            except (No, TypeError, KeyError): continue
                            if ty and ty[-1] == '*': h.ret = h.fun.ret = ty; break
        for h in H:
            if h.fun: h.fun.args = [p[0] for p in h.params]

    def hint(s):
        """types of unknown members from the prototypes they meet"""
        out = defaultdict(list)
        def see(cls, e, t):
            if isinstance(e, Ld) and isinstance(e.base, Ld) and e.base.base is None and e.base.off in PLAIN: cls = PLAIN[e.base.off][0]
            elif not isinstance(e, Ld) or e.base != 'this': return
            if e.size == 4 and t and t != 'void *' and t[-1] == '*': out[cls, e.off].append(t)
        for fs in s.funs.values():
            for f in fs.values():
                for n in flat(f.body):
                    if n[0] == 'call':
                        for e, t in n[3]: see(f.cls, e, t.replace('const char', 'char') if t != 'const char *' else t)
                        if n[1][0] == 'm' and n[2] is not None:
                            q = n[1][1] or isinstance(n[1][-1], Helper) and n[1][-1].cls
                            if q: see(f.cls, n[2], q + ' *')
                    elif n[0] == 'set' and isinstance(n[2], Res): see(f.cls, n[1], n[2].ret)
        return out

    def functions(s, c):
        for k, a in sorted(c.over.items()):
            if k == 2: continue
            d, _ = s.w.slot(c.name, k)
            if d is None: s.fail[c.name, f'slot {k}', a] = 'slot without declaration'; continue
            r, n, args = sig(d); yield a, 'method', r, n, [re.sub(r'\ba\d+$', '', x).strip() for x in args]
        if c.row['has_ctor'] and s.first('ctor', c): yield int(c.row['ctor'], 16), 'ctor', None, c.name, []
        if c.row['has_dtor']: yield int(c.row['dtor'], 16), 'dtor', None, '~' + c.name, []
    def first(s, k, c):                                                              # a class without own constructor inherits the row value of its base
        return s.vt_in(c.name, int(c.row[k], 16))
    def vt_in(s, n, a): return struct.pack('<I', s.w.cls[n].vt + M.base) in M.read(a, F[a]['size'])

    def methods(s, c): return {sig(d)[1] for b in [*s.w.bases(c.name), *(x for x in s.todo if s.w.isa(x.name, c.name))] for d in b.slots.values()}

    def records(s, c):
        w = s.w; c.recs = None; c.props = {}
        if c.name not in w.chain: return
        last, ch, p, n = w.chain[c.name]; c.last = last
        try: _, text, syms = evgen.emit(last, ch, p, n, w.rec, w.vals, w.evcls)
        except (ValueError, KeyError, UnicodeError) as e: text = None
        for b in ch:
            q = w.rec[b]['w']; t = evtype(q); nm = evgen.name(w.rec[b])
            if t and isinstance(q[8], int) and 0 < q[8] < 0x100000:
                n = ID(nm); n += '_' if n in s.methods(c) else ''
                c.props[q[8]] = (t[0] + ' *', n, []) if q[5] & 2 else (t[0], n, t[1])   # type flag 2: table on the heap
            for z in (9, 10):
                if isinstance(q[z], int) and 0 < q[z] < 0x100000: c.props.setdefault(q[z], ('unsigned char' if z == 9 else 'int', ID(nm) + ('_flags' if z == 9 else '_count'), []))
        for o, (ty, nm, d) in list(c.props.items()):                                # colour records say 16 bytes even where the member is a vec3_t
            if ty == 'vec4_t' and o + 12 in c.props: c.props[o] = ('vec3_t', nm, d)
        if text:
            for b, e in re.findall(r'class (\w+)[^{]*\{[^}]*?static evalue_def_t (evd_\w+); static evalue_def_t \*last_evalue_def', text):      # an engine class with records of its own
                if b in w.cls and w.cls[b].engine: text = text.replace(f'{b}::last_evalue_def()', f'&{b}::{e}')
            L = text.split('\n'); body = [l for l in L if l.startswith(('static ', 'extern ', 'evalue_def_t '))]; c.recs = [re.sub(r' : public \w+', '', l) for l in L if (m := re.match(r'class (\w+)', l)) and m[1] not in w.cls] + body
            for b in ch:
                d = w.rec[b]['w'][3]; l = next(l for l in body if f'::evd_{evgen.name(w.rec[b])} = ' in l); m = re.match(r'.*? = \{ .*?, ".*?", 0, &?(\w+),', l)
                if isinstance(d, tuple): d = d[1] + M.base if d[0] == 'mem' else 0
                if m and m[1][:4] == 'def_' and isinstance(d, int):
                    ty = next(re.match(rf'static (?:const )?(.*?)\b{m[1]}\b', x)[1].strip() for x in body if re.match(rf'static .*\b{m[1]}\b', x)); s.syms[c.name, d - M.base] = (m[1], ty)

    # ---- pass 2: who owns which field
    def layout(s):
        w = s.w; acc = {}; hints = s.hint()
        for c in s.todo:
            A = acc[c.name] = {}
            for f in s.funs[c.name].values():
                for l in f.fields:
                    if l.base == 'this' and l.off >= 4: A.setdefault(l.off, []).append(l)
        for n, _ in PLAIN.values():
            c = w.cls[n]; by = defaultdict(list)
            for fs in s.funs.values():
                for f in fs.values():
                    for l in f.fields:
                        if l.base == 'this' and f.cls == n or isinstance(l.base, Ld) and l.base.base is None and PLAIN.get(l.base.off, ('',))[0] == n: by[l.off].append(l)
            for o, L in sorted(by.items()):
                z = max(l.size for l in L); h = hints.get((n, o), [])
                if not any(s.covered(c, o + k) for k in range(z)): c.members[o] = (max(sorted(set(h)), key=h.count) if h and z == 4 else {1: 'bool', 2: 'short', 4: 'float' if any(l.kind == 'f' for l in L) else 'int', 8: 'double'}[z], f'field_{o:x}', [])
        for c in s.todo:                                                            # sizes, base first
            st = w.start(c.name); m = {**{o: (t, None, []) for o, t in s.embedded(c).items()}, **c.props}; c.start = st
            for o, v in m.items():
                if o >= st and o not in c.members: c.members[o] = v
            if c.size is None:
                e = [st]
                for o, (t, n, d) in c.members.items():
                    z = w.sizeof(t) or 4
                    for x in d: z *= x
                    e.append(o + z)
                e += [o + max(l.size for l in L) for o, L in acc[c.name].items()]; c.size = max(e) + 3 & ~3
        for c in s.todo:
            for o, L in acc[c.name].items():
                for b in w.bases(c.name):
                    if b.engine or b.start <= o < b.size: break
                if not b.engine: s.used[b.name].update(L)
        for c in s.todo:
            names = {n for b in w.bases(c.name) for _, n, _ in b.members.values() if n}; pin = s.pinnames(c)
            for o, (t, n, d) in sorted(c.members.items()):
                if n is None:
                    n = pin.get(o) or f'field_{o:x}'
                    while n in names: n += '_pin' if t == 'pin_t' else '_'
                    c.members[o] = (t, n, d); names.add(n)
            pos = 0
            for o in sorted(c.members):
                t, n, d = c.members[o]; z = w.sizeof(t) or 4
                for x in d: z *= x
                if o < pos: print('overlap', c.name, hex(o), n); del c.members[o]
                else: pos = o + z
            by = defaultdict(list)
            for l in s.used[c.name]: by[l.off].append(l)
            for o, L in sorted(by.items()):
                if s.covered(c, o): continue
                z = max(l.size for l in L)
                if o % min(z, 4): z = 1                                             # several small members read at once
                if any(s.covered(c, o + k) for k in range(z)): continue
                f = any(l.kind == 'f' for l in L) or z == 4 and any(s.looksf(c, o) for _ in [0])
                h = [t for b in s.todo if w.isa(b.name, c.name) for t in hints.get((b.name, o), [])] if z == 4 else []
                c.members[o] = (max(set(h), key=lambda x: (h.count(x), x)), f'field_{o:x}', []) if h else ({1: 'bool', 2: 'short', 4: 'float' if f else 'int', 8: 'double'}[z], f'field_{o:x}', [])
    def looksf(s, c, o):
        for b in s.todo:
            if s.w.isa(b.name, c.name):
                for f in s.funs[b.name].values():
                    for n in flat(f.body):
                        if n[0] == 'set' and n[1].base == 'this' and n[1].off == o and isinstance(n[2], int) and 0x30000000 < abs(n[2]) & 0x7fffffff < 0x50000000 and n[2] != -1: return True
    def covered(s, c, o):
        k = [x for x in c.members if x <= o]
        if not k: return False
        k = max(k); t, n, d = c.members[k]; z = s.w.sizeof(t) or 4
        for x in d: z *= x
        return o < k + z
    def embedded(s, c):
        out = {}
        for f in s.funs[c.name].values():
            for o, t, _ in (f.mctor if f.role == 'ctor' else f.mdtor if f.role == 'dtor' else []):
                if o and s.w.sizeof(t): out[o] = t
        return out
    def pinnames(s, c):
        out = {}
        for b in s.todo:
            if b is c or s.w.isa(b.name, c.name) and b.row['ctor'] == c.row['ctor']:
                for f in s.funs[b.name].values():
                    for n in flat(f.body):
                        if n[0] == 'call' and n[1][-2] == 'regp' and n[2] == 'this':
                            p, q = n[3][0][0], n[3][1][0]
                            if isinstance(p, tuple) and p[0] == 'at' and isinstance(q, tuple) and q[0] == 'ga': out.setdefault(p[2], ID(M.cstr(q[1])))
        return out

    # ---- pass 3: text
    def header(s, c):
        w = s.w; L = []; pos = c.start; H = {c.base} if not w.cls[c.base].engine else set()
        def pad(o, al):
            nonlocal pos
            if o > pos and (o - pos >= 4 or (-pos) % al != o - pos): L.append(f'\tchar unk_{pos:x}[{o - pos}];'); pos = o
        for o, (t, n, d) in sorted(c.members.items()):
            z = w.sizeof(t); 
            if not z: continue
            pad(o, 1 if z == 1 or t == 'char' else 2 if t == 'short' else 4); tot = z
            for x in d: tot *= x
            L.append(f'\t{decl_(t, n)}{"".join(f"[{x}]" for x in d)};' + f'\t// {o:#x}'); pos = o + tot
            if t in w.cls and not w.cls[t].engine: H.add(t)
        if c.size - pos >= 4: pad(c.size, 4)
        if c.row['has_ctor'] and s.first('ctor', c): L.append(f'\t{c.name}();')
        if c.row['has_dtor']: L.append(f'\tvirtual ~{c.name}();')
        b = w.cls[c.base]; n0 = b.n if not b.engine else w.rows[w.id[b.name]]['slots']; c.inline = {}
        for k in range(3 if c.n else 0, c.n):
            if k >= n0 and k not in c.slots: c.slots[k] = f'void vf_{k}()'
        order = sorted(set(c.over) | set(range(n0, c.n)))
        for k in order:
            if k == 2: continue
            d, _ = w.slot(c.name, k)
            if d: 
                f = s.funs[c.name].get((c.over.get(k), sig(d)[1])); t = None
                if f and k in (0, 1, 20) and f.size <= 16: t = s.text(c, f, True)
                L.append(f'\tvirtual {re.sub(r" ?[(]void[)]$", "()", d)}' + (f' {{ {t} }}' if t else ' = 0;' if k in c.pure else ';') + (f'\t// slot {k}' if k >= n0 else ''))
        for a, (n, own) in sorted(s.helpers(c).items()): L.append(f'\t{n};')
        if c.name in w.chain:
            L.append('\tstatic evalue_def_t ' + ', '.join('evd_' + evgen.name(w.rec[x]) for x in w.chain[c.name][1]) + ';')
            L.append(f'\tstatic evalue_def_t *last_evalue_def() {{ return &evd_{evgen.name(w.rec[c.last])}; }}')
        E = sorted({f'class {x};' for l in L for x in re.findall(r'\b(\w+) [*&]', l.split('//')[0]) if x in w.cls and not w.cls[x].engine and x != c.name}) + sorted({x for x in s.externs.get(c.name, {}).values()})
        return '\n'.join([f'// {c.row["name"] or "unregistered class"}: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.', f'#ifndef GAME_{c.name.upper()}_H', f'#define GAME_{c.name.upper()}_H',
               *([] if H else ['#include "game/game.h"']), *[f'#include "game/gen/{h}.h"' for h in sorted(H)], '', *E, *([''] if E else []), f'class {c.name} : public {c.base} {{\t// size {c.size:#x}', 'public:', *L, '};', '', '#endif', ''])
    def plain_header(s, n, v):
        c = s.w.cls[n]; L = []; pos = 0
        for o, (t, m, d) in sorted(c.members.items()):
            if o > pos: L.append(f'\tchar unk_{pos:x}[{o - pos}];')
            L.append(f'\t{decl_(t, m)};\t// {o:#x}'); pos = o + s.w.sizeof(t)
        for a, (x, _) in sorted(s.helpers(c).items()): L.append(f'\t{x};')
        fw = sorted({x for l in L for x in re.findall(r'\w+', l.split('//')[0]) if x in s.w.cls and not s.w.cls[x].engine and x != n} | {'vprocess_t'})
        return '\n'.join(['// Object without virtual functions behind a global pointer of the module; recovered by tools/classgen.py, all names are ours.', f'#ifndef GAME_{n.upper()}_H', f'#define GAME_{n.upper()}_H', '#include "game/game.h"',
            *(f'class {x};' for x in fw), '', f'class {n} {{\t// size unknown', 'public:', *L, '};', f'extern {n} *{v};', '', '#endif', ''])
    def proto(s, h, q=''):
        A = ', '.join(decl_(p[0], p[1]) for p in h.params); return decl_(h.ret, f'{q}{h.name}({A})')
    def helpers(s, c): return {h.rva: (s.proto(h), 1) for h in s.w.helpers.values() if h and h.cls == c.name}

    def symbols(s, c):
        """data a function may name: property defaults of this class, class name pointers"""
        d = {a: v for (n, a), v in s.syms.items() if n == c.name}; e = s.externs.setdefault(c.name, {})
        class D(dict):
            def get(q, a, z=None):
                if a in d: return d[a]
                if a in M.imports: return z
                if M.section_of(a) == '.data' and a in M.relocset and M.section_of(M.u32(a) - M.base) in ('.data', '.rdata'):
                    t = M.cstr(M.u32(a) - M.base)
                    if re.fullmatch(r'[\w.\- ]{2,40}', t): n = s.nameptr(a, t); e[a] = f'extern const char *{n};'; return n, 'const char *'
                return z
        return D()
    def nameptr(s, a, t):
        n = s.ptrs.get(a)
        if not n:
            n = ID('classname_' + t)
            while n in s.ptrs.values(): n += '_'
            s.ptrs[a] = n
        return n
    def text(s, c, f, inline=False):
        try:
            r = Render(s.w, f, s.symbols(c)); 
            if not hasattr(f, 'ready'): r.prepare(f.body); f.ready = r.inl
            r.inl = f.ready; body = f.body; il = ''
            if 'init' in f.variant and f.role == 'ctor':
                k = 0; q = [(n, re.fullmatch(r'\w+', r.lval(n[1])[0])) for n in itertools.takewhile(lambda n: n[0] == 'set' and n[3] < f.vtt and n[1].base == 'this', body)]
                q = list(itertools.takewhile(lambda x: x[1] and x[0][1].off in c.members, q)); body = body[len(q):]
                il = ' : ' + ', '.join(f'{m[0]}({r.ex(n[2], r.lval(n[1])[1])})' for n, m in q) if q else ''
            L = r.out(body, 1)
            if inline: return ' '.join(x.strip() for x in L)
            A = ', '.join(decl_(t, f'a{i + 1}') for i, t in enumerate(f.args)); h = f'{(c.name if f.name[0] == "~" or f.role == "ctor" else f.cls) + "::" if f.cls else ""}{f.name}({A})'
            if f.role == 'method': h = decl_(f.ret, h)
            h += il
            return '\n'.join([h, '{', *L, '}'])
        except No as e: s.fail[c.name, f.name, f.rva] = str(e)
        except (RecursionError, TypeError, KeyError, IndexError, AttributeError, ValueError) as e: s.fail[c.name, f.name, f.rva] = 'internal render ' + repr(e)[:80]

    def data_of(s, c):
        """addresses of data that belongs to the translation unit of a class: class name pointer, property records"""
        A = [a for a, n in s.ptrs.items() if s.owner.get(a) == c.name]
        return ([min(s.w.chain[c.name][1])] if c.name in s.w.chain else []) or A

    def types_used(s, c, f):
        """game classes a function looks into through pointers"""
        for n in flat(f.body):
            for e in exprs(n):
                for x in nodes(e):
                    q = f'{s.w.km.get((f.cls, x.off))}' if isinstance(x, Ld) and x.base == 'this' else (x.helper.ret if x.helper else x.ret or '')[:-1].strip() if isinstance(x, Res) else (x.t or '')[:-1].strip() if isinstance(x, Var) else ''
                    if q in s.w.cls and not s.w.cls[q].engine: yield [q]

    def source(s, c, drop=()):
        w = s.w; T = [f'// Generated from the original by tools/classgen.py; names: see the header.', *(['#include "game/weapon_states.h"'] if any(weapon_header(a) for a in s.data_of(c)[:1]) else []), f'#include "game/gen/{c.name}.h"', *[f'#include "game/gen/{n}.h"' for n, _ in PLAIN.values()], '']
        own = [a for a, n in s.ptrs.items() if s.owner.get(a) == c.name]
        for a in sorted(own): T.append(f'const char *{s.ptrs[a]} = {cstring(M.cstr(M.u32(a) - M.base))};')
        if own: T.append('')
        if c.recs: T += [x for x in c.recs if not x.startswith('evalue_def_t')] + [''] + [x for x in c.recs if x.startswith('evalue_def_t')] + ['']
        c.lines = {}; k0 = next(i for i, x in enumerate(T) if 'game/gen/' in x) + 1
        for (a, n), f in sorted(s.funs[c.name].items(), key=lambda x: x[0][0]):
            if (a, n) in drop: continue
            k = [k for k, x in c.over.items() if x == a and k in (0, 1, 20)]
            if k and f.size <= 16: continue
            t = f.src = s.text(c, f)
            if t:
                for x in sorted({h.cls for h in f.uses if h.this and h.cls} | {x for x in re.findall(r'\b(\w+_[et]) \*', t) if x in w.cls and not w.cls[x].engine} | {y for v in s.types_used(c, f) for y in v}):
                    if x != c.name and f'#include "game/gen/{x}.h"' not in T: T.insert(k0, f'#include "game/gen/{x}.h"'); c.lines = {k: (l + 1, z) for k, (l, z) in c.lines.items()}
                for x in sorted({w.home[x] for x in re.findall(r'\b(\w+)\(', t) if x in w.home}):
                    if f'#include "{x}"' not in T: T.insert(k0, f'#include "{x}"'); c.lines = {k: (l + 1, z) for k, (l, z) in c.lines.items()}
                for h in sorted((h for h in f.uses if not h.this), key=lambda h: h.rva):
                    if f'{s.proto(h)};' not in T: T += [f'{s.proto(h)};']
                c.lines[a, n] = (sum(x.count('\n') + 1 for x in T) + 1, t.count('\n') + 1); T += [t, '']
        return '\n'.join(T)

    def names(s):
        """decorated names of the slots, read from the vtables the compiler builds for the generated classes"""
        T = '\n'.join(f'#include "game/gen/{c.name}.h"' for c in s.todo) + '\n' + '\n'.join(f'struct P_{c.name} : {c.name} {{ P_{c.name}(); }}; P_{c.name}::P_{c.name}() {{}}' for c in s.todo)
        o = Obj(cc.build(T, match.PROFILES['dll'] + FLAGS)); S = {}
        at = {y.name: y for y in o.symbols.values() if y.section > 0}
        for c in s.todo:
            y = at.get(f'??_7P_{c.name}@@6B@'); q = o.sections[y.section - 1]; v = {(r.off - y.value) // 4: o.symbols[r.sym].name for r in q.relocs}
            if len(v) != c.n: print('slot count', c.name, len(v), c.n)
            for k, a in c.over.items():
                if k == 2: S[f'??_G{c.name}@@UAEPAXI@Z'] = {'rva': hex(a), 'evidence': 'vtable slot 2'}
                elif k in v and f'@{c.name}@@' in v[k]: S[v[k]] = {'rva': hex(a), 'evidence': f'vtable slot {k} at {c.vt + 4 * k:#x}; class and member names: see tools/classgen.py'}
                else: print('slot name', c.name, k, v.get(k))
            if c.row['has_ctor'] and s.first('ctor', c): S[f'??0{c.name}@@QAE@XZ'] = {'rva': c.row['ctor'], 'evidence': 'stores the vtable of the class after the base constructor'}
            if c.row['dtor']: S[f'??1{c.name}@@UAE@XZ'] = {'rva': c.row['dtor'], 'evidence': 'called by the scalar deleting destructor in vtable slot 2'}
        for c in s.todo: S[f'??_7{c.name}@@6B@'] = {'rva': hex(c.vt), 'evidence': 'virtual table stored by the constructor (db/vtables.json)'}
        for a, n in s.ptrs.items(): S[f'?{n}@@3PBDB'] = {'rva': hex(a), 'evidence': 'pointer to the class name string'}
        return S


def engine_order():
    """p3_entities.h with the virtual functions of world_e in vtable order (the import thunks in every game vtable name the slots;
    the compiler places overloads in reverse order of declaration). Written next to the generated headers until the source header is corrected."""
    t = (INC / 'p3/p3_entities.h').read_text(); L = t.split('\n'); i = next(k for k, l in enumerate(L) if '// vslot 95' in l and 'dispose_visible' in l) if any('dispose_visible();  // vslot 95' in l for l in L) else None
    if i is not None:
        j = next(k for k, l in enumerate(L) if 'stencil_portals();  // vslot 97' in l); L[i], L[j] = L[j].replace('vslot 97', 'vslot 95'), L[i].replace('vslot 95', 'vslot 97')
    q = [k for k, l in enumerate(L) if ' visible(' in l and 'vslot 10' in l]
    if len(q) == 2 and 'const vec3_t &, unsigned' in L[q[0]]: L[q[0]], L[q[1]] = L[q[1]], L[q[0]]
    put((INC / 'game/entities.h'), '// Local copy of p3/p3_entities.h with corrected virtual function order (tools/classgen.py: engine_order).\n' + '\n'.join(L).replace('#include "p3_', '#include "p3/p3_'))


REG = 0xd7aa0
REG_HEAD = """// Entity classes the module offers to the engine: factories and their registration. Generated from the original by tools/classgen.py;
// class names, categories and flags are original strings and values, the identifiers of functions and types are ours.
#include "game/game.h"
#include "p3/p3_process.h"
#include "game/gen/game_module_t.h"
%s

typedef entity_base_t *(*entity_factory_t)(const char *);
P3_IF(void, script_register, (const char *, const char *, int, int, entity_base_t *(*)(const char *, entity_factory_t), void (*)(entity_base_t *), entity_factory_t));

void set_process_lock(void (*lock)(), void (*unlock)());
void register_assets();
void lock_process();
void unlock_process();

static void delete_entity(entity_base_t *e)
{
	if (game_module->process)
		game_module->process->unlock();
	if (e)
		delete e;
}

static entity_base_t *create_entity(const char *name, entity_factory_t factory)
{
	vprocess_t *process = game_module->process;
	entity_base_t *e = factory(name);
	if (!e)
		error("%%s: entity '%%s' not found", "<duke_base>", name);
	else if (process)
		process->lock();
	return e;
}

static void register_class(const char *name, const char *category, int flag0, int flag1, entity_factory_t factory)
{
	script_register(name, category, flag0, flag1, create_entity, delete_entity, factory);
}

"""


def registration(g):
    """the unit with all factories and the registration function; the table is read from the pushed arguments of the original"""
    w = g.w; I = list(MD.disasm(M.read(REG, F[REG]['size']), REG)); P = []; rg = {}; T = []; S = {}
    of = {int(c.row['factory'], 16): c for c in w.cls.values() if not c.engine and c.row.get('factory')}
    for i in I:
        o = i.operands
        if i.mnemonic == 'mov' and o[1].type == X.X86_OP_MEM: rg[MD_reg(o[0].reg)] = ('p', o[1].mem.disp - M.base)
        elif i.mnemonic == 'push': P.append(rg[MD_reg(o[0].reg)] if o[0].type == X.X86_OP_REG else o[0].imm)
        elif i.mnemonic == 'call':
            if o[0].imm == 0xd7a70: T.append(P[-5:][::-1])
            P = [] if o[0].imm != 0xd7a70 else P[:-5]
    E, N, L, H = {}, [], [], set()
    for n, cat, f0, f1, fac in T:
        c = of.get(fac - M.base); s = M.cstr(cat - M.base)
        if c is None: raise SystemExit(f'factory {fac - M.base:#x} without class')
        if isinstance(n, tuple):
            q = g.ptrs.get(n[1]) or 'classname_' + ID(M.cstr(M.u32(n[1]) - M.base))
            if g.ptrs.get(n[1]) is None and q in g.ptrs.values(): q += '_2'                # a second pointer to an equal string
            E[q] = n[1]; n = q
        else: n = cstring(M.cstr(n - M.base))
        L.append(f'\tregister_class({n}, {cstring(s)}, {f0}, {f1}, new_{c.name});')
        if c.name not in H: H.add(c.name); N.append(f'static entity_base_t *new_{c.name}(const char *)\n{{\n\treturn new {c.name};\n}}\n')
        S[f'?new_{c.name}@@YAPAVentity_base_t@@PBD@Z'] = {'rva': hex(fac - M.base), 'evidence': f'factory argument of the registration call in {REG:#x}'}
    for n, a in E.items(): S[f'?{n}@@3PBDB'] = {'rva': hex(a), 'evidence': f'class name argument in {REG:#x}'}
    ce = 'QAVentity_base_t'
    S.update({'?register_classes@@YAXXZ': {'rva': hex(REG), 'evidence': 'called once, from 0xde370'}, '?game_module@@3PAVgame_module_t@@A': {'rva': '0x1869dc', 'evidence': 'global read in 0xd79f0 and 0xd7a20'},
        '?register_class@@YAXPBD0HHP6APAVentity_base_t@@0@Z@Z': {'rva': '0xd7a70', 'evidence': f'called for every class from {REG:#x}'},
        '?create_entity@@YAPAVentity_base_t@@PBDP6APAV1@0@Z@Z': {'rva': '0xd7a20', 'evidence': 'fifth argument of script_register in 0xd7a70'},
        '?delete_entity@@YAXPAVentity_base_t@@@Z': {'rva': '0xd79f0', 'evidence': 'sixth argument of script_register in 0xd7a70'},
        '?set_process_lock@@YAXP6AXXZ0@Z': {'rva': '0xf95c0', 'evidence': f'called from {REG:#x}'}, '?register_assets@@YAXXZ': {'rva': '0xf95e0', 'evidence': f'called from {REG:#x}'},
        '?lock_process@@YAXXZ': {'rva': '0xe5e00', 'evidence': f'argument of set_process_lock in {REG:#x}'}, '?unlock_process@@YAXXZ': {'rva': '0xe5e20', 'evidence': f'argument of set_process_lock in {REG:#x}'}})
    text = REG_HEAD % '\n'.join(f'#include "game/gen/{h}.h"' for h in sorted(H)) + '\n'.join(N) + '\n' + ''.join(f'extern const char *{n};\n' for n in sorted(E)) + '\nvoid register_classes()\n{\n\tset_process_lock(lock_process, unlock_process);\n\tregister_assets();\n' + '\n'.join(L) + '\n}\n'
    return text, S


def put(p, t):
    """write a generated file when its content changes (other processes may be reading it)"""
    for k in range(40):
        try:
            if not p.exists() or p.read_bytes() != t.encode('ascii'): p.write_bytes(t.encode('ascii'))
            return
        except PermissionError: time.sleep(.1)
    raise SystemExit(f'cannot write {p}')


def main(a):
    if '--dump' not in a: (ROOT / 'config/symbols_game.json').write_text('{}\n'); match.known.cache_clear()     # our own names of the last run are not input
    engine_order(); M.relocset = set(M.relocs); km, kh, returned, kc = {}, {}, {}, {}
    for turn in range(4):                                                           # member and helper types found in one pass open more code in the next
        w = World(); w.plain(); w.km, w.kh = km, kh; w.returned = returned; w.kc = kc; g = Gen(w)
        if turn == 3: break
        g.externs, g.ptrs, g.owner = {}, {}, {}; g.scan(); g.layout(); g.helper_types()
        km = {(c.name, o): t[:-1].strip() for c in w.cls.values() if not c.engine for o, (t, _, d) in c.members.items() if t[-1:] == '*' and not d and t[:-1].strip() in w.cls}
        kc = {a: h.cls for a, h in w.helpers.items() if h and h.cls and h.this}
        kh = {a: (h.ret, [p[0] for p in h.params]) for a, h in w.helpers.items() if h}
    g.externs, g.ptrs, g.owner = {}, {}, {}
    if '--dump' in a:
        k = a.index('--dump'); r = int(a[k + 1], 16); g.scan(); g.layout(); g.helper_types()
        for (x, n), f in g.funs[a[k + 2]].items():
            if x == r: print(g.text(w.cls[a[k + 2]], f))
        print([v for k_, v in g.fail.items() if k_[2] == r]); return
    g.scan(); g.layout(); g.helper_types(); only = [x for x in a if x[0] != '-']
    H = {c.name: g.header(c) for c in g.todo}
    for c in g.todo: g.source(c)                                                     # collects names
    for x, n in g.ptrs.items():
        q = [c.name for c in g.todo if any(z == x for f in g.funs[c.name].values() for l in f.fields if l.base is None for z in [l.off])]
        g.owner[x] = next((c for c in q if (w.cls[c].row['name'] or '') == M.cstr(M.u32(x) - M.base)), q[0] if q else None)
    H = {c.name: g.header(c) for c in g.todo}
    GEN.mkdir(parents=True, exist_ok=True); OUT.mkdir(parents=True, exist_ok=True)
    for d in (GEN, OUT):
        for p in d.iterdir():
            if p.stem not in H and p.stem not in {n for n, _ in PLAIN.values()}: p.unlink()
    for n, t in H.items(): put((GEN / f'{n}.h'), t)
    for n, v in PLAIN.values(): put((GEN / f'{n}.h'), g.plain_header(n, v))
    S = g.names(); own = {}
    sf = ROOT / 'config/symbols_game.json'; put(sf, json.dumps({'duke_base': S}, indent=0, sort_keys=True) + '\n'); match.known.cache_clear()
    def build(c):
        drop = set(g.pruned.get(c.name, ()))
        for _ in range(40):
            t = g.source(c, drop); put((OUT / f'{c.name}.cpp'), t)
            try: return c, drop, Obj(cc.build(OUT / f'{c.name}.cpp', match.PROFILES['dll'] + FLAGS))
            except cc.CompileError as e:
                bad = {int(x) for x in re.findall(rf'{c.name}\.cpp\((\d+)\) : (?:fatal )?error', str(e))}; hit = {k for k, (l, n) in c.lines.items() if any(l <= b < l + n for b in bad)}
                if not hit - drop:
                    if c.recs and any('evalue_def_t' in x for x in t.split('\n')): c.note = str(e)[:600]; c.recs = None; continue
                    return c, drop, str(e)[:1500]
                for k in hit: g.fail[c.name, k[1], k[0]] = 'compile: ' + next(l for l in str(e).splitlines() if any(f'({b})' in l for b in range(c.lines[k][0], sum(c.lines[k]))))[-110:]
                drop |= hit
    text, q = registration(g); S.update(q); reg = ROOT / 'src/duke_base/register.cpp'; put(reg, text)
    todo = [c for c in g.todo if not only or c.name in only]; B = {}
    def register():
        put(sf, json.dumps({'duke_base': S}, indent=0, sort_keys=True) + '\n'); match.known.cache_clear()
        fns = list(match.functions(Obj(cc.build(reg, match.PROFILES['dll'] + FLAGS)), 'duke_base', 'register')); match.settle(fns)
        for f in fns:
            if f.state != 'STRICT' : print(f.state, f.name, hex(f.rva or 0), str(f.why)[:200])
        q = {f.rva: f.state for f in fns if f.rva}; print('register.cpp', count(q)); return q
    if '--reg' in a: register(); return
    def make(cs):
        with ThreadPoolExecutor(12) as ex: B.update((c.name, (c, d, o)) for c, d, o in ex.map(build, cs))
        for c, drop, o in B.values():                                               # helpers: the name carries the call target read from the original
            for y in [] if isinstance(o, str) else o.symbols.values():
                m = re.match(r'\?sub_([0-9a-f]+)@', y.name)
                if m: h = w.helpers[int(m[1], 16)]; S[y.name] = {'rva': '0x' + m[1], 'evidence': 'direct call target in the original, name ours; called from ' + ' '.join(sorted({hex(r) for _, r in h.callers})[:4])}
        put(sf, json.dumps({'duke_base': S}, indent=0, sort_keys=True) + '\n'); match.known.cache_clear()
        r = report(g, B.values()); return r
    first = make(todo); g.first = dict(first); ok = {a for a, s in first.items() if s == 'STRICT'}; print('first', count(first))
    def bad(c, r): return [(k, f) for k, f in g.funs[c.name].items() if k not in B[c.name][1] and k in c.lines and r.get(k[0]) != 'STRICT']
    if '--once' in a: return
    for V in ({'load'}, {'tail'}, {'tail', 'load'}, {'offset'}):      # statement orders that compile to different code
        cs = [c for c in todo if bad(c, first)]; T = [(c, k, f) for c in cs for k, f in bad(c, first)]
        old = {id(f): f.variant for *_, f in T}
        for *_, f in T: f.variant = frozenset(V)
        r = make(cs); n = 0
        for c, k, f in T:
            if r.get(k[0]) == 'STRICT': first[k[0]] = 'STRICT'; n += 1
            else: f.variant = frozenset()
        print('variant', '+'.join(sorted(V)), 'solves', n)
    near = {}
    for _ in range(4):                                                              # the sources keep what matches; the rest goes to near/
        r = make(todo); n = 0
        for c in todo:
            if isinstance(B[c.name][2], str): continue
            for k, f in bad(c, r): g.pruned.setdefault(c.name, set()).add(k); near.setdefault(c.name, []).append(f'// {k[0]:#x}\n{f.src}\n'); n += 1
        if not n: break
    p = ROOT / 'build/workers/GAME/near'; p.mkdir(exist_ok=True)
    for q in p.iterdir(): q.unlink()
    for c, L in near.items(): (p / f'{c}.cpp').write_text('\n'.join(L), newline='\n')
    print('pruned', sum(map(len, near.values())), 'classes', count(r)); q = register(); print('together', count({**r, **q, **{x: 'STRICT' for x, s in [*r.items(), *q.items()] if s == 'STRICT'}}))
    R_ = [f'src/duke_base/evalues/{c.name}.cpp' for c in todo if c.recs and not isinstance(B[c.name][2], str) and (ROOT / f'src/duke_base/evalues/{c.name}.cpp').exists()]
    (ROOT / 'build/workers/GAME/replaces.json').write_text(json.dumps(R_, indent=0) + '\n')      # property units whose records the class units define
    (ROOT / 'config/units_game.json').write_text(json.dumps({'units': [{'module': 'duke_base', 'src': 'src/duke_base/register.cpp', 'flags': ['-GX']}] + [{'module': 'duke_base', 'src': f'src/duke_base/classes/{c.name}.cpp', 'flags': ['-GX']} for c in todo if not isinstance(B[c.name][2], str)]}, indent=1) + '\n', newline='\n')


def name_offsets():
    """Property records name the member instead of its offset (same bytes). Members come from the generated headers, own class first."""
    H = {}
    def hdr(c):
        if c not in H:
            p = ROOT / f'src/include/game/gen/{c}.h'; H[c] = ({}, None)
            if p.exists():
                t = p.read_text(encoding='latin1'); b = re.search(r'class ' + re.escape(c) + r' : public (\w+)', t); k = t[t.index('class ' + c):]
                H[c] = ({int(o, 16): n for n, o in re.findall(r'^\t[\w :*<>]+?[ *](\w+)(?:\[\w+\])*;\s*// (0x[0-9a-f]+)$', k, re.M)}, b and b[1])
        return H[c]
    def sub(m):
        k = c = m[1]; o = int(m[4], 16)
        while k and o not in hdr(k)[0]: k = hdr(k)[1]
        return f'{c}::{m[2]}{m[3]}, -1, offsetof({c}, {hdr(k)[0][o]}), -1, -1' if k else m[0]
    for p in (ROOT / 'src/duke_base/classes').glob('*.cpp'):
        t = p.read_text(encoding='latin1'); u = re.sub(r'(\w+)::(evd_\w+)( = \{[^\n]*?), -1, (0x[0-9a-f]+), -1, -1', sub, t)
        if u != t:
            if '<stddef.h>' not in u: i = [m.end() for m in re.finditer(r'^#include [^\n]*\n', u, re.M)][-1]; u = u[:i] + '#include <stddef.h>\n' + u[i:]
            p.write_bytes(u.encode('latin1'))


def count(r): n = defaultdict(lambda: [0, 0]); [(n[s].__setitem__(0, n[s][0] + 1), n[s].__setitem__(1, n[s][1] + F[a]['size'] if a in F else n[s][1])) for a, s in r.items()]; return dict(n)


def report(g, B):
    fns = []
    for c, drop, o in B:
        if isinstance(o, str): print('COMPILE', c.name, o); continue
        fns += list(match.functions(o, 'duke_base', c.name))
    match.settle(fns); best = {}
    for f in fns:
        if f.rva is not None and (f.rva not in best or best[f.rva].state != 'STRICT'): best[f.rva] = f
    n = defaultdict(lambda: [0, 0])
    for f in best.values(): n[f.state][0] += 1; n[f.state][1] += len(f.data)
    g.fns = fns
    (ROOT / 'build/workers/GAME/result.json').write_text(json.dumps(dict(fail=[[*k, v] for k, v in g.fail.items()], fns=[[f.unit, f.name, f.rva, len(f.data), f.state, f.why] for f in fns]), indent=0))
    return {a: f.state for a, f in best.items()}


if __name__ == '__main__':
    if '--dump' not in sys.argv: raise SystemExit('src/duke_base/classes and src/include/game/gen were generated by this tool once (commit cf5a406) and are maintained by hand since. Use --dump.')
    main(sys.argv[1:])
