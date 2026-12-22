"""Exported/imported API of the 17 modules, run-time resolved C API slots, p3shared classes and virtual tables.

  python -I tools/apidb.py            write db/api.json (exports, imports, slots, cfuncs) and db/api_classes.json
  python -I tools/apidb.py --stats    the measured numbers and the controls of every inference
"""
import bisect, collections, functools, json, re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import mod, MODULES, FIRST_PARTY, ROOT
import capstone
from capstone.x86 import *
import demangle as D
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True; MD.skipdata = True
hx = lambda v: None if v is None else f'{v:#x}'


# ---- code access ---------------------------------------------------------------------------------------------------------
class I:                                                     # light copy of a capstone instruction (rva based)
    __slots__ = 'a n m ops'.split()
    def __init__(s, i, base):
        s.a, s.n, s.m, s.ops = i.address, i.size, i.mnemonic, []
        if i.id == 0: return
        for o in i.operands:
            if o.type == X86_OP_REG: s.ops.append(('r', i.reg_name(o.reg)))
            elif o.type == X86_OP_IMM: s.ops.append(('i', o.imm & 0xffffffff))
            else: s.ops.append(('m', i.reg_name(o.mem.base) if o.mem.base else None, i.reg_name(o.mem.index) if o.mem.index else None, o.mem.disp, o.size))


@functools.lru_cache(None)
def code(key):
    """Linear disassembly of .text (VC6 keeps switch tables after the function, skipdata resynchronises on them)."""
    m = mod(key); a, e = m.text; return [I(i, m.base) for i in MD.disasm(m.read(a, e - a), a)]


@functools.lru_cache(None)
def index(key): return {i.a: k for k, i in enumerate(code(key))}


def absmem(m, o): return o[3] - m.base & 0xffffffff if o[0] == 'm' and not o[1] and not o[2] else None


# ---- 1. exports and imports ----------------------------------------------------------------------------------------------
def exports():
    out = []
    for k in MODULES:
        m = mod(k); by = collections.defaultdict(list)
        ed = m.pe.OPTIONAL_HEADER.DATA_DIRECTORY[0]
        for o, r, n in m.exports: by[r].append(n)
        for o, r, n in m.exports:
            sec = m.section_of(r); d = D.parse(n) if n[:1] == '?' else None
            kind = 'forwarder' if ed.VirtualAddress <= r < ed.VirtualAddress + ed.Size else 'code' if m.in_text(r) else 'data'
            row = dict(module=k, ordinal=o, rva=hx(r), kind=kind, name=n)
            if d: row['decl'] = D.undname(d)
            if len(by[r]) > 1: row['alias'] = len(by[r])
            out.append(row)
    return out


def uses(m, slot):
    """How code refers to an absolute slot: call [slot], jmp [slot] import thunk, or load."""
    c = collections.Counter(); v = struct.pack('<I', slot + m.base); a, e = m.text; p = m.img.find(v, a, e); th = []
    while p >= 0:
        o = m.img[p - 2:p]
        if o == b'\xff\x15': c['call'] += 1
        elif o == b'\xff\x25':                            # import thunks stand in a run of 6-byte jumps; a lone one is an inline tail call
            if b'\xff\x25' in (m.img[p - 8:p - 6], m.img[p + 4:p + 6]): c['thunk'] += 1; th.append(p - 2)
            else: c['tailjmp'] += 1
        elif o[1] == 0xa1 or o[0] in (0x8b, 0x3b, 0x89) and o[1] & 0xc7 == 5: c['load'] += 1
        else: c['other'] += 1
        p = m.img.find(v, p + 1, e)
    return c, th


def imports(exp):
    prov = {(r['module'], r['name']): r for r in exp}; out = []
    for k in MODULES:
        m = mod(k); rel = collections.Counter(); dcall = collections.Counter(); thunks = {}
        rows = []; hint = {i.address - m.base: i.hint for d in getattr(m.pe, 'DIRECTORY_ENTRY_IMPORT', []) for i in d.imports}
        for slot, (dll, n) in sorted(m.imports.items()):
            c, th = uses(m, slot); src = dll.rsplit('.', 1)[0]; p = prov.get((src, n))
            if src in MODULES and not p: raise SystemExit(f'{k}: {dll}!{n} is not exported')
            rows.append((slot, dll, n, c, th, p))
            for t in th: thunks[t + m.base] = slot
        if thunks:                                           # direct calls and vtable/pointer uses of the import thunks
            for i in code(k):
                if i.m in ('call', 'jmp') and i.ops and i.ops[0][0] == 'i' and i.ops[0][1] + m.base in thunks: dcall[thunks[i.ops[0][1] + m.base]] += 1
            for r in m.relocs:
                if m.u32(r) in thunks: rel[thunks[m.u32(r)]] += 1
        for slot, dll, n, c, th, p in rows:
            row = dict(module=k, dll=dll, name=n, iat=hx(slot), kind=p['kind'] if p else None)
            if p: row['hint_ok'] = hint[slot] == p['ordinal'] - 1    # hint = index in the provider's name table at link time
            row.update({a: c[a] for a in ('call', 'tailjmp', 'load', 'other') if c[a]})
            if th: row.update(thunk=hx(th[0]), thunk_calls=dcall[slot], thunk_pointers=rel[slot])   # calls: declared without dllimport; pointers: vtables
            out.append(row)
    return out


# ---- 2. run-time resolved C API ------------------------------------------------------------------------------------------
def slots(exp):
    """Symbolic straight-line execution: push name; push module; call GetProcAddress; mov [slot], eax."""
    cexp = collections.defaultdict(list)
    for r in exp:
        if r['name'] not in ('DLL_register', 'DLL_shutdown'): cexp[r['name']].append(r['module'])
    out = []
    for k in FIRST_PARTY:
        m = mod(k); gpa = [s for s, (d, n) in m.imports.items() if n == 'GetProcAddress']
        if not gpa: continue
        gpa = gpa[0]; reg, st = {}, []
        for i in code(k):
            o = i.ops
            if i.m == 'push':
                x = o[0]; st.append(x[1] if x[0] == 'i' else reg.get(x[1]) if x[0] == 'r' else None)
            elif i.m == 'pop': st and st.pop(); reg.pop(o[0][1] if o else None, None)
            elif i.m == 'mov':
                d, s = o
                if d[0] == 'r':
                    reg.pop(d[1], None)
                    if s[0] == 'm' and absmem(m, s) == gpa: reg[d[1]] = 'GPA'
                    elif s[0] == 'r' and s[1] in reg: reg[d[1]] = reg[s[1]]
                    elif s[0] == 'i': reg[d[1]] = s[1]
                elif s[0] == 'r' and isinstance(reg.get(s[1]), tuple) and absmem(m, d) is not None:
                    n, sa, ca = reg[s[1]]; p = cexp.get(n, [])
                    out.append(dict(module=k, name=n, slot=hx(absmem(m, d)), store=hx(i.a), call=hx(ca), string=hx(sa), provider=p[0] if len(p) == 1 else p or None))
            elif i.m == 'call':
                x = o[0]; is_gpa = x[0] == 'm' and absmem(m, x) == gpa or x[0] == 'r' and reg.get(x[1]) == 'GPA'
                nm = st[-2] if is_gpa and len(st) > 1 else None
                for r in ('eax', 'ecx', 'edx'): reg.pop(r, None)
                if is_gpa:
                    del st[-2:]
                    if isinstance(nm, int) and m.section_of(nm - m.base) in ('.data', '.rdata'): reg['eax'] = (m.cstr(nm - m.base), nm - m.base, i.a)
            elif i.m in ('ret', 'jmp', 'int3'): reg.clear(); st.clear()
            elif o and o[0][0] == 'r' and i.m not in ('test', 'cmp'):
                reg.pop(o[0][1], None)
    # one string stored in two different variables: the second is another variable whose string was miscopied
    seen = {}; asked = {r['name'] for r in out}
    for r in out:
        a = seen.setdefault((r['module'], r['name']), r['slot'])
        if a != r['slot']:
            c = [n for n in cexp if n.startswith(r['name'] + '_') and n not in asked]
            r.update(variable=c[0] if len(c) == 1 else r['name'] + '_2', variable_source='inferred')
    return out


def slot_calls(k, slotset, fns=()):
    """Per slot: call sites (direct, or through a register loaded from it in the same straight-line stretch) and argument evidence."""
    m = mod(k); C = code(k); res = {s: dict(calls=0, regcalls=0, loads=0, ev=[]) for s in [*slotset, *fns]}; reg = {}; npush = 0
    for q, i in enumerate(C):
        o = i.ops; t = None
        if i.m == 'call':
            s = absmem(m, o[0]) if o[0][0] == 'm' else reg.get(o[0][1]) if o[0][0] == 'r' else o[0][1] if o[0][1] in fns else None
            if s in res:
                res[s]['calls' if o[0][0] != 'r' else 'regcalls'] += 1; n = None
                for j in C[q + 1:q + 12]:                    # first stack adjustment before anything that uses the stack
                    if j.m == 'add' and j.ops[0] == ('r', 'esp') and j.ops[1][0] == 'i': n = j.ops[1][1] // 4; break
                    if j.m == 'pop' and j.ops[0][1] == 'ecx': n = 1; break
                    if j.m in ('push', 'call', 'ret', 'pop', 'leave') or j.m[0] == 'j': break
                res[s]['ev'].append((npush, n))
            for r in ('eax', 'ecx', 'edx'): reg.pop(r, None)
            npush = 0
        elif i.m == 'push': npush += 1
        elif i.m == 'sub' and o[0] == ('r', 'esp') and o[1][0] == 'i': npush += o[1][1] // 4
        elif i.m == 'add' and o[0] == ('r', 'esp'): npush = 0
        elif i.m == 'mov' and o[0][0] == 'r':
            s = absmem(m, o[1]); reg.pop(o[0][1], None)
            if s in res: reg[o[0][1]] = s; res[s]['loads'] += 1
        elif i.m == 'ret' or i.m == 'jmp': reg.clear(); npush = 0
        elif i.m[0] == 'j': npush = 0
        elif o and o[0][0] == 'r' and i.m not in ('test', 'cmp'): reg.pop(o[0][1], None)
    return res


def callee_args(m, rva, depth=0):
    """Lower bound of the argument count from [esp+x]/[ebp+x] accesses, with esp tracked along every path.  Returns (n, floats)."""
    idx, C = index(m.key), code(m.key); work, seen, mx, fl = [(rva, 0, None)], set(), 0, set()
    while work and len(seen) < 6000:
        a, sp, bp = work.pop()
        while a in idx and a not in seen:
            seen.add(a); i = C[idx[a]]; o = i.ops; nxt = a + i.n
            for q, x in enumerate(o):
                if x[0] != 'm': continue
                off = x[3] + sp if x[1] == 'esp' else x[3] + bp if x[1] == 'ebp' and bp is not None else None
                if off is not None and 4 <= off < 0x100:
                    mx = max(mx, off // 4)
                    if i.m in ('fld', 'fcomp', 'fcom', 'fmul', 'fadd', 'fsub', 'fsubr', 'fdiv', 'fdivr') and x[4] == 4: fl.add(off // 4)
            if i.m == 'push': sp -= 4
            elif i.m == 'pop':
                sp += 4
                if o[0][1] == 'ebp': bp = None
            elif i.m in ('add', 'sub') and o[0] == ('r', 'esp') and o[1][0] == 'i': sp += (1 if i.m == 'add' else -1) * (o[1][1] if o[1][1] < 1 << 31 else o[1][1] - (1 << 32))
            elif i.m == 'mov' and o[:2] == [('r', 'ebp'), ('r', 'esp')]: bp = sp
            elif i.m == 'mov' and o[:2] == [('r', 'esp'), ('r', 'ebp')]: sp = bp if bp is not None else sp
            elif i.m == 'call':
                sp += stdcall_pop(m, o[0])
            elif i.m == 'ret': break
            elif i.m == 'jmp':
                if o[0][0] == 'i':
                    if sp == 0 and depth < 3 and o[0][1] not in seen: n, f = callee_args(m, o[0][1], depth + 1); mx = max(mx, n); fl |= f; break
                    nxt = o[0][1]
                else: break
            elif i.m[0] == 'j': work.append((o[0][1], sp, bp))
            a = nxt
    return mx, fl


@functools.lru_cache(None)
def winapi():
    """Parameter bytes of the Win32 imports from the stdcall decoration in the import libraries of the pinned toolchain."""
    d = {}
    for f in Path('C:/tools/msvc6_sp5_pp/VC98/LIB').glob('*.LIB'):
        if f.name.upper() in ('KERNEL32.LIB', 'USER32.LIB', 'GDI32.LIB', 'WINMM.LIB', 'WSOCK32.LIB', 'ADVAPI32.LIB', 'DSOUND.LIB'):
            d.update({a.decode(): int(b) for a, b in re.findall(rb'__imp__(\w+)@(\d+)', f.read_bytes())})
    return d


@functools.lru_cache(None)
def _retn(key, rva):
    idx, C = index(key), code(key)
    for i in C[idx[rva]:idx[rva] + 4000] if rva in idx else ():
        if i.m == 'ret': return i.ops[0][1] if i.ops else 0
    return 0


def stdcall_pop(m, o):
    """Bytes removed by the callee: ret N of a local target, or the parameter bytes of a decorated non-cdecl import."""
    if o[0] == 'i': return _retn(m.key, o[1])
    s = absmem(m, o)
    if s in m.imports:
        d, n = m.imports[s]; g = re.fullmatch(r'_\w+@(\d+)', n)
        if g or n in winapi(): return int(g[1]) if g else winapi()[n]
        if n[:1] == '?':
            t = D.parse(n)
            if t['kind'] == 'function' and t['type'][1] != '__cdecl': return 4 * argwords(t['type'])
    return 0


def argwords(t):
    n = 0
    for a in t[3]:
        if a[0] == 'cv': a = a[2]
        if a == ('prim', 'void') or a == ('prim', '...'): continue
        n += {'double': 2, '__int64': 2, 'unsigned __int64': 2}.get(a[1], 1) if a[0] == 'prim' else SIZEW.get(a[2], 1) if a[0] == 'named' else 1
    return n


SIZEW = {'vec3_t': 3, 'vec4_t': 4, 'quat_t': 4, 'vec2_t': 2}


# ---- pmd.dll CodeView: genuine types ---------------------------------------------------------------------------------------
@functools.lru_cache(None)
def cv():
    import codeview; return codeview.CodeView(mod('pmd'))


def cvtype(i, bools=True):
    """CodeView type index -> demangle type.  VC6 emits bool as T_UCHAR: such leaves become ('prim', 'uchar_or_bool')."""
    import codeview; T = cv().types
    if i < 0x1000:
        b = ('prim', 'uchar_or_bool' if i & 0xff == 0x20 else codeview.PRIM[i & 0xff]); return ('ptr', b, '') if i >> 8 & 7 else b
    t = T[i]; k = t['k']
    if k == 'LF_MODIFIER':
        q = {1: 'const', 2: 'volatile', 3: 'const volatile'}.get(t['attr'] & 3); x = cvtype(t['t']); return ('cv', q, x) if q else x
    if k == 'LF_POINTER': return ('ref' if t['mode'] == 1 else 'ptr', cvtype(t['t']), 'const' if t['attr'] >> 10 & 1 and t['mode'] != 1 else '')
    if k == 'LF_ARRAY':
        e = cvtype(t['t']); z = cvsize(t['t']); n = t['size'] // z if z else 0
        return ('arr', [n] + e[1], e[2]) if e[0] == 'arr' else ('arr', [n], e)
    if k in ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION', 'LF_ENUM'): return ('named', {'LF_CLASS': 'V', 'LF_STRUCTURE': 'U', 'LF_UNION': 'T', 'LF_ENUM': 'W4'}[k], t['name'])
    if k in ('LF_PROCEDURE', 'LF_MFUNCTION'):
        a = tuple(cvtype(x) if x else ('prim', '...') for x in T[t['args']]['a']); q = ''
        if k == 'LF_MFUNCTION' and t['this']:
            x = T[t['this']]; p = T.get(x['t'], {})
            if p.get('k') == 'LF_MODIFIER': q = {1: 'const', 2: 'volatile', 3: 'const volatile'}[p['attr'] & 3]
        return ('func', codeview.CALL[t['call']], cvtype(t['ret']), a or (('prim', 'void'),), q, None)
    if k == 'LF_BITFIELD': return ('bits', cvtype(t['t']), t['len'], t['pos'])
    raise ValueError(k)


def cvsize(i):
    import codeview; T = cv().types
    if i < 0x1000: return 4 if i >> 8 & 7 else codeview.PSIZE.get(i & 0xff, 0)
    t = T[i]; k = t['k']
    if k == 'LF_POINTER': return 4
    if k in ('LF_MODIFIER', 'LF_BITFIELD', 'LF_ENUM'): return cvsize(t['t'])
    return t.get('size', 0)


@functools.lru_cache(None)
def cv_signatures():
    """name -> (type, source) for the C API: function pointer globals and procedures of pmd.dll."""
    out = {}
    for sc in cv().scopes.values():
        for r in sc:
            if r['k'] == 'S_GDATA32':
                n = r['name'].removeprefix('_imp__'); t = cvtype(r['t'])
                if t[0] == 'ptr' and t[1][0] == 'func': out[n] = (t[1], 'codeview_data' if n != r['name'] else 'codeview')
            elif r['k'] == 'S_GPROC32' and re.fullmatch(r'pmd_\w+|DLL_register', r['name']): out.setdefault(r['name'], (cvtype(r['t']), 'codeview'))
    return out


def cfuncs(exp, sl):
    """One record per C API name: signature (pmd CodeView = proven) or inferred argument count."""
    known = cv_signatures(); ev = collections.defaultdict(list); tot = collections.defaultdict(lambda: [0, 0]); users = collections.defaultdict(set); direct = collections.Counter()
    for k in FIRST_PARTY:                                    # the provider's own direct calls carry the same argument evidence
        f = {int(r['rva'], 16): r['name'] for r in exp if r['module'] == k and r['name'][:1] != '?' and r['kind'] == 'code' and 'alias' not in r}
        for a, d in slot_calls(k, (), f).items(): ev[f[a]] += d['ev']; direct[f[a]] += d['calls']
    for k in {r['module'] for r in sl}:
        rows = {int(r['slot'], 16): r['name'] for r in sl if r['module'] == k}
        for s, d in slot_calls(k, rows).items():
            n = rows[s]; ev[n] += d['ev']; tot[n][0] += d['calls'] + d['regcalls']; tot[n][1] += 1
            for r in sl:
                if r['module'] == k and r['name'] == n: r.update(calls=d['calls'] + d['regcalls'], via_reg=d['regcalls'])
            if d['calls'] + d['regcalls']: users[n].add(k)
    names = {}; twins = [r['name'] for r in exp if r['module'] == 'prism3d' and r['name'][0] == '?']
    for r in exp:
        if r['module'] in FIRST_PARTY and r['name'][:1] != '?' and r['kind'] == 'code': names.setdefault(r['name'], []).append(r)
    out = []
    for n in sorted(set(names) | set(tot)):
        e = names.get(n, [None])[0]; row = dict(name=n, module=e and e['module'], rva=e and e['rva'], slots=tot[n][1], calls=tot[n][0], direct=direct[n], users=sorted(users[n]))
        c = collections.Counter(b for a, b in ev[n] if b is not None and a == b)
        soft = [b for a, b in ev[n] if b is not None]; site = None
        if c: site = c.most_common(1)[0][0]
        elif soft: site = min(soft)
        elif ev[n] and not any(a for a, b in ev[n]): site = 0
        callee, fl = callee_args(mod(e['module']), int(e['rva'], 16)) if e else (None, set())
        row.update(site_args=site, site_votes=sum(c.values()), callee_args=callee)
        tw = next((x for x in twins if not e and D.parse(x)['base'].replace('obstrucion', 'obstruction') == n), None)
        if tw: t = D.parse(tw)['type']; row.update(sig=D.decl(t, n), evidence='strong', source='misspelled export ' + tw, args=argwords(t))
        elif n in known:
            t, src = known[n]; row.update(sig=D.decl(t, n), evidence='proven', source=src, args=argwords(t), variadic=('prim', '...') in t[3])
        else:
            if c and (c[site] > 1 or site == callee): a, q = site, 'inferred_site'               # pushes before the call == bytes removed right after it
            elif site is not None and site == callee: a, q = site, 'inferred_both'
            elif callee is not None: a, q = callee, 'lower_bound'
            else: a, q = None, 'unknown'
            row.update(args=a, evidence=q)
            if fl: row['float_args'] = sorted(fl)
            if len(c) > 1: row['votes'] = dict(c.most_common(3))       # several counts: variadic, or a deferred cleanup
        out.append(row)
    return out


# ---- 3. p3shared classes and virtual tables --------------------------------------------------------------------------------
def func_extent(m, rva):
    """Reachable straight-line extent: up to a ret/jmp with no known branch beyond it."""
    idx, C = index(m.key), code(m.key); far = rva; out = []
    for i in C[idx[rva]:] if rva in idx else ():
        out.append(i)
        if i.m[0] == 'j' and i.ops and i.ops[0][0] == 'i' and rva <= i.ops[0][1] < rva + 0x4000 and i.m != 'jmp': far = max(far, i.ops[0][1])
        if i.m in ('ret', 'jmp') and i.a >= far: break
    return out


def this_calls(ext):
    """Direct calls made with ecx == this (base subobject at offset 0; members use lea ecx, [this+n])."""
    th = {'ecx'}; out = []
    for i in ext:
        if i.m == 'call':
            if i.ops[0][0] == 'i' and 'ecx' in th: out.append(i)
            th -= {'eax', 'ecx', 'edx'}
        elif i.ops and i.ops[0][0] == 'r' and i.m not in ('cmp', 'test', 'push'):
            r = i.ops[0][1]; th = th | {r} if i.m == 'mov' and i.ops[1][0] == 'r' and i.ops[1][1] in th else th - {r}
    return out


def vtables(k):
    """Runs of .rdata relocations to code whose first word is stored by code through a register (mov [reg], imm32)."""
    m = mod(k); ro = m.sections['.rdata']; rel = set(m.relocs_in(ro[0], ro[0] + ro[1])); starts = set()
    for i in code(k):
        if i.m == 'mov' and i.ops[0][0] == 'm' and i.ops[0][1] and i.ops[1][0] == 'i' and i.ops[1][1] - m.base in rel and m.in_text(m.u32(i.ops[1][1] - m.base) - m.base):
            starts.add(i.ops[1][1] - m.base)
    out = {}
    for s in starts:
        p, sl = s, []
        while p in rel and m.in_text(m.u32(p) - m.base) and (p == s or p not in starts): sl.append(m.u32(p) - m.base); p += 4
        out[s] = sl
    return out


def classes(exp):
    m = mod('p3shared'); byrva = collections.defaultdict(list); cl = collections.defaultdict(lambda: dict(methods=[], statics=[]))
    for r in exp:
        if r['module'] != 'p3shared' or r['name'][:1] != '?': continue
        d = D.parse(r['name'])
        if d['kind'] == 'string' or not d['scope']: continue
        c = '::'.join(d['scope']); byrva[int(r['rva'], 16)].append(d)
        cl[c]['statics' if d['kind'] == 'data' else 'methods'].append(d)
    keys = {}                                                # class key of every name seen in any mangled name
    for k in MODULES:
        for n in {x[2] for x in mod(k).exports} | {x[1] for x in mod(k).imports.values()}:
            if n[:1] == '?' and n[:4] != '??_C':
                for _, key, nm in D.walk(tuple(D.parse(n).get('type') or ())): keys.setdefault(nm, set()).add(key)
    for t in cv().types.values():
        if t['k'] in ('LF_CLASS', 'LF_STRUCTURE'): keys.setdefault(t['name'], {'V' if t['k'] == 'LF_CLASS' else 'U'})
    T = {t['name']: t for t in cv().types.values() if t['k'] in ('LF_CLASS', 'LF_STRUCTURE') and not t['prop'] & 0x80}
    vt = vtables('p3shared'); own, base = {}, {}
    for c, d in cl.items():
        st = {}
        for f in d['methods']:
            if f.get('special') not in ('ctor', 'dtor') or f['special'] == 'dtor' and not f['virtual']: continue
            rva = int(next(r['rva'] for r in exp if r['name'] == f['name'] and r['module'] == 'p3shared'), 16); ext = func_extent(m, rva)
            v = [i.ops[1][1] - m.base for i in ext if i.m == 'mov' and i.ops[0][0] == 'm' and i.ops[0][3] == 0 and i.ops[1][0] == 'i' and i.ops[1][1] - m.base in vt]
            calls = [x for i in this_calls(ext) for x in byrva.get(i.ops[0][1], []) if x.get('special') == f['special'] and x['scope'] != f['scope']]
            if v: st[f['special']] = v[-1] if f['special'] == 'ctor' else v[0]
            if f['special'] == 'ctor' and calls: base.setdefault(c, calls[0]['scope'][-1])
            if v and len(v) > 1: st['inlined_' + f['special']] = v[:-1] if f['special'] == 'ctor' else v[1:]
        d['vt'] = st
        x = {st[q] for q in ('ctor', 'dtor') if q in st}
        if len(x) == 1: own[c] = x.pop()
        elif x: d['vt_conflict'] = sorted(x)
    # An exported string literal belongs to an exported function defined inside its class body (control: build/workers/API/REPORT.md)
    strs = {int(r['rva'], 16) + m.base: r['name'] for r in exp if r['module'] == 'p3shared' and r['name'][:4] == '??_C'}; inlstr, dflt = {}, {}
    for r in exp:
        if r['module'] != 'p3shared' or r['kind'] != 'code' or r['name'][0] != '?': continue
        e = func_extent(m, int(r['rva'], 16)); u = [strs[o[1]] for i in e for o in i.ops if o[0] == 'i' and o[1] in strs]
        if len(e) == 2 and u: inlstr[r['name']] = D.parse(u[0])['text']
        if r['name'][:4] == '??_F': dflt['::'.join(D.parse(r['name'])['scope'])] = [i.ops[0][1] for i in e if i.m == 'push'][::-1]
    byvt = {v: c for c, v in own.items()}; basesrc = {}
    for c in cl:
        t = T.get(c); b = None
        if t:
            b = [cv().types[f['t']]['name'] for f in cv().types[t['f']]['m'] if f['k'] == 'LF_BCLASS']; basesrc[c] = 'codeview'; base[c] = b[0] if b else None
        elif c in base: basesrc[c] = 'ctor_call'
        else:
            inl = cl[c]['vt'].get('inlined_ctor') or cl[c]['vt'].get('inlined_dtor')
            if inl: base[c] = byvt.get(inl[-1] if 'inlined_ctor' in cl[c]['vt'] else inl[0]); basesrc[c] = 'inlined_vtable_store' if base[c] else 'inlined_unknown_base'
    def anc(c):
        r = []
        while c and c not in r: r.append(c); c = base.get(c)
        return r
    # candidate method names per (class, slot); a slot keeps one name through a hierarchy, so candidates intersect over the family
    sig = lambda d: '~' if d.get('special') == 'dtor' else (d['base'], d['type'][3], d['type'][4])
    cand = {}
    for c, v in own.items():
        A = anc(c)
        for n, tgt in enumerate(vt[v]):
            cand[c, n] = {sig(d) for d in byrva.get(tgt, []) if d['kind'] == 'function' and d['virtual'] and d['scope'][-1] in A}
            f = func_extent(m, tgt)                          # scalar deleting destructor: calls the class destructor, tests bit 0 of the flag argument
            if any(i.m == 'call' and i.ops[0][0] == 'i' and any(d.get('special') == 'dtor' and d['scope'][-1] in A for d in byrva.get(i.ops[0][1], [])) for i in f[:8]) and len(f) < 20: cand[c, n] = {'~'}
    name = {}
    for (c, n), s in cand.items():
        fam = [x for x in own if (c in anc(x) or x in anc(c)) and (x, n) in cand]; r = set(s)
        for x in fam:
            if cand[x, n]: r = r & cand[x, n] if r else set(cand[x, n])
        name[c, n] = r
    voff = {}                                                # genuine slot names (CodeView introducing virtuals)
    for c, t in T.items():
        for f in cv().types[t['f']]['m']:
            for a, ty, v in [(f['attr'], f['t'], f['voff'])] if f['k'] == 'LF_ONEMETHOD' else cv().types[f['ml']]['m'] if f['k'] == 'LF_METHOD' else ():
                if v is not None and f['name'] != '__vecDelDtor': voff[c, v // 4] = '~' if f['name'][0] == '~' else D.decl(('func', '') + (None,) + cvtype(ty)[3:5] + (None,), f['name'])
    # a slot introduced by a class holds one of the virtuals it declares itself, never an override of a known base slot
    nb = lambda s: re.sub('uchar_or_bool|unsigned char', 'bool', s)
    txt = lambda s: s if s == '~' else nb(D.decl(('func', '', None, s[1], s[2], None), s[0]))
    for c in own:
        A = anc(c); b = next((a for a in A[1:] if a in own), None); lo = len(vt[own[b]]) if b else 0
        known = {nb(voff[a, n]) for a in A for n in range(200) if (a, n) in voff}
        for n in range(lo, len(vt[own[c]])):
            if len(name[c, n]) > 1:
                mine = {sig(d) for d in cl[c]['methods'] if d['kind'] == 'function' and d['virtual']}
                r = {s for s in name[c, n] if s in mine and txt(s) not in known}
                if r: name[c, n] = r
        for x in own:                                        # propagate to the derived tables
            if c in anc(x)[1:]:
                for n in range(lo, len(vt[own[c]])):
                    if name[c, n]: name[x, n] = set(name[c, n])
    # a virtual method occupies one slot per class: elimination
    ch = True
    while ch:
        ch = False
        for c in own:
            N = len(vt[own[c]]); done = {next(iter(name[c, n])) for n in range(N) if len(name[c, n]) == 1}
            for n in range(N):
                if len(name[c, n]) > 1 and name[c, n] & done and len(name[c, n] - done) >= 1: name[c, n] = name[c, n] - done; ch = True
    out = []
    for c in sorted(cl):
        d = cl[c]; row = dict(name=c, key='/'.join(D.KEY[x] for x in sorted(keys.get(c, ()))) or None, module='p3shared', codeview_size=T[c]['size'] if c in T else None)
        if c in base: row.update(base=base[c], base_source=basesrc.get(c))
        if c in own:
            row['vtable'] = hx(own[c]); row['vtable_proof'] = [q for q in ('ctor', 'dtor') if q in d['vt']]; row['slots'] = []
            for n, tgt in enumerate(vt[own[c]]):
                s = name[c, n]; intro = c
                for a in anc(c)[1:]:
                    if a in own and n < len(vt[own[a]]): intro = a
                nm = [x if x == '~' else D.decl(('func', '', None, x[1], x[2], None), x[0]) for x in sorted(s, key=str)]
                bt = own.get(base.get(c)); inh = bt is not None and n < len(vt[bt]) and vt[bt][n] == tgt
                g = next((voff[a, n] for a in anc(c) if (a, n) in voff), None)
                if g: nm = [g] if not any(x.split('(')[0] == g.split('(')[0] for x in nm) else [x for x in nm if x.split('(')[0] == g.split('(')[0]][:1]
                row['slots'].append([n, hx(tgt), nm[0] if len(nm) == 1 else nm or None, 'codeview' if g else None if not nm else 'export' if len({x['name'] for x in byrva.get(tgt, [])}) < 2 else 'export_icf', intro if base.get(c) in own or not base.get(c) else None, 'inherited' if inh else 'intro' if intro == c else 'override'])
        row['methods'] = [[x['base'], x['access'], 'static' if x['static'] else 'virtual' if x['virtual'] else '', x['name']] for x in d['methods']]
        row['statics'] = [[x['base'], x['access'], D.decl(x['type'], keys=True), x['name']] for x in d['statics']]
        s = [[x['name'], inlstr[x['name']]] for x in d['methods'] if x['name'] in inlstr]
        if s: row['inline_in_class'] = s
        s = [[x['name'], dflt['::'.join(x['scope'])]] for x in d['methods'] if x['base'] == "`default constructor closure'"]
        if s: row['ctor_defaults'] = s[0][1]
        if 'vt_conflict' in d: row['vtable_conflict'] = [hx(x) for x in d['vt_conflict']]
        out.append(row)
    return out, vt, own


def pointers(exp):
    """Undecorated data exports of p3shared: function pointers get the signature of the decorated functions stored in them."""
    m = mod('p3shared'); by = collections.defaultdict(list); known = cv_signatures(); out = []
    for r in exp:
        if r['module'] == 'p3shared' and r['kind'] == 'code': by[int(r['rva'], 16)].append(r['name'])
    rel = set(m.relocs); st = collections.defaultdict(set)
    for i in code('p3shared'):
        if i.m == 'mov' and i.ops[1][0] == 'i' and absmem(m, i.ops[0]) is not None and m.in_text(i.ops[1][1] - m.base): st[absmem(m, i.ops[0])].add(i.ops[1][1] - m.base)
    for r in exp:
        if r['module'] != 'p3shared' or r['kind'] != 'data' or r['name'][0] == '?': continue
        a = int(r['rva'], 16); t = set(st[a])
        if a in rel and m.in_text(m.u32(a) - m.base): t.add(m.u32(a) - m.base)
        sg = {D.decl(D.parse(n)['type'], '') for x in t for n in by[x] if n[0] == '?'}
        row = dict(name=r['name'], rva=r['rva'], targets=[hx(x) for x in sorted(t)], target_names=sorted(n for x in t for n in by[x]))
        if r['name'] in known: row.update(sig=D.decl(('ptr', known[r['name']][0], ''), r['name']), evidence='proven', source='codeview')
        elif len(sg) == 1: ty = next(D.parse(n)['type'] for x in t for n in by[x] if n[0] == '?'); row.update(sig=D.decl(('ptr', ty, ''), r['name']), evidence='proven', source='mangled_target')
        else: row.update(evidence='function_pointer' if t else 'unknown')
        out.append(row)
    return out


def glue(sl):
    """The generated *_if_init functions: consecutive slot stores between two function starts, in source order."""
    pm = {}; out = []
    for sc in cv().scopes.values():
        for r in sc:
            if r['k'] == 'S_GPROC32' and r['name'].endswith('_if_init'): pm[r['rva']] = r['name']
    for k in dict.fromkeys(r['module'] for r in sl):
        if k == 'prism3d': continue
        C, idx = code(k), index(k); cur = None
        for r in [r for r in sl if r['module'] == k]:
            a = int(r['call'], 16)
            if cur is None or a >= cur['end']:
                q = idx[a]
                while not (C[q - 1].m in ('ret', 'nop', 'int3') and C[q].a % 16 == 0): q -= 1
                e = func_extent(mod(k), C[q].a); cur = dict(module=k, rva=C[q].a, end=e[-1].a + e[-1].n, names=[], vars=[]); out.append(cur)
            cur['names'].append(r['name']); cur['vars'].append(r.get('variable', r['name']))
    ref = {tuple(g['names']): pm.get(g['rva']) for g in out if g['module'] == 'pmd'}
    first = {g['names'][0]: pm.get(g['rva']) for g in out if g['module'] == 'pmd'}
    return [dict(module=g['module'], rva=hx(g['rva']), size=g['end'] - g['rva'], name=ref.get(tuple(g['names'])) or first.get(g['names'][0]), n=len(g['names']), names=g['names'], **({'vars': g['vars']} if g['vars'] != g['names'] else {})) for g in out]


def build():
    e = exports(); i = imports(e); s = slots(e); c = cfuncs(e, s); p = pointers(e); k, vt, own = classes(e)
    return dict(exports=e, imports=i, slots=s, cfuncs=c, pointers=p, glue=glue(s)), k, vt, own


def dump(path, obj):
    with open(path, 'w', newline='\n') as f:
        if isinstance(obj, list): f.write('[\n' + ',\n'.join(json.dumps(r) for r in obj) + '\n]\n')
        else: f.write('{\n' + ',\n'.join(f'"{k}": [\n' + ',\n'.join(json.dumps(r) for r in v) + '\n]' for k, v in obj.items()) + '\n}\n')


def stats(db, cls):
    C = collections.Counter; E, S, F = db['exports'], db['slots'], db['cfuncs']
    print('exports', len(E), 'distinct names', len({r['name'] for r in E}), dict(C(r['module'] for r in E)))
    print('  kinds', dict(C(r['kind'] for r in E)), 'names sharing an address', sum('alias' in r for r in E), 'addresses shared', len({(r['module'], r['rva']) for r in E if 'alias' in r}))
    p = [r for r in E if r['module'] == 'p3shared']; g = C(r['rva'] for r in p); print('  p3shared', len(p), dict(C(r['kind'] for r in p)), 'code addresses', len({r['rva'] for r in p if r['kind'] == 'code'}), 'largest groups', g.most_common(4))
    fp = set(FIRST_PARTY); I = [r for r in db['imports'] if r['dll'].rsplit('.', 1)[0] in MODULES]
    for k in MODULES:
        x = [r for r in I if r['module'] == k and r['dll'] == 'p3shared.dll']
        if x: print(f"  {k} imports from p3shared: {len(x)} (code {sum(r['kind'] == 'code' for r in x)}, data {sum(r['kind'] == 'data' for r in x)}), direct calls through import thunks {sum(r.get('thunk_calls', 0) for r in x)}")
    print('  p3shared exports imported by nobody', len({r['name'] for r in p} - {r['name'] for r in I if r['dll'] == 'p3shared.dll'}), '; import hints equal to the export index', sum(r['hint_ok'] for r in I), 'of', len(I))
    api = [r for r in S if r['module'] != 'prism3d']; print('slots', len(api), dict(C(r['module'] for r in api)), 'names', len({r['name'] for r in api}))
    print('  names no module exports', sorted({r['name'] for r in api if not r['provider']}))
    print('  stored twice', sorted({(r['module'], r['name']) for r in api if C((x['module'], x['slot']) for x in api)[r['module'], r['slot']] > 1}))
    print('  call sites', sum(r.get('calls', 0) for r in api), 'slots never called', sum(not r.get('calls') for r in api))
    import genheaders; T = genheaders.pmd_globals(); pm = [r for r in api if r['module'] == 'pmd']; m = mod('pmd')
    print('  control: pmd slot names equal to COFF', sum(r['name'] in T for r in pm), '/', len(pm))
    print('C functions', len(F), dict(C(r['evidence'] for r in F)))
    K = [r for r in F if r['evidence'] == 'proven' and not r['variadic']]
    for q, f in (('site voted', lambda r: r['site_votes'] > 1 or r['site_votes'] and r['site_args'] == r['callee_args']), ('site == callee', lambda r: r['site_args'] is not None and r['site_args'] == r['callee_args']), ('callee alone', lambda r: r['callee_args'] is not None)):
        x = [r for r in K if f(r)]; v = 'callee_args' if q == 'callee alone' else 'site_args'
        print(f"  control on proven signatures, {q}: exact {sum(r[v] == r['args'] for r in x)}/{len(x)}, over {[r['name'] for r in x if r[v] > r['args']]}, under {len([r for r in x if r[v] < r['args']])}")
    print('p3shared classes', len(cls), 'methods', sum(len(r['methods']) for r in cls), 'statics', sum(len(r['statics']) for r in cls), 'with CodeView layout', sum(r['codeview_size'] is not None for r in cls), 'key unknown', sum(not r['key'] for r in cls))
    V = [(r, x) for r in cls for x in r.get('slots', ())]; print('  vtables', sum('slots' in r for r in cls), 'slots', len(V), dict(C(f"{x[3]}{' ambiguous' if isinstance(x[2], list) else ''}" for r, x in V)), 'introduced', sum(x[5] == 'intro' for r, x in V))


if __name__ == '__main__':
    db, cls, vt, own = build()
    if '--stats' in sys.argv: stats(db, cls); sys.exit()
    dump(ROOT / 'db/api.json', db); dump(ROOT / 'db/api_classes.json', cls)
    print({k: len(v) for k, v in db.items()}, 'classes', len(cls), 'vtables', len(vt), 'named', len(own))
