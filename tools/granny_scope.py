"""What the 52 Granny exports imported by skmod.dll need: python -I proposal/granny_scope.py [--json OUT]   (run in the root of a tree)
lower: direct calls, code addresses in instructions, EH handlers with their funclets, and virtual slots that a reached call instruction can use on a class whose vtable a reached function sets last
upper: the same, but every slot of every vtable a reached function refers to, and every code address in the data object it refers to
Both start from the exports, the DLL entry and the start-up initialisers of every unit that has a reached function (repeated until nothing changes)."""
import bisect, json, sys
from collections import Counter, defaultdict
from pathlib import Path
sys.path.insert(0, str(next(q for q in Path(__file__).resolve().parents if (q / 'tools/pelib.py').exists() and (q / 'db').exists()) / 'tools'))
from pelib import mod, pefile, ROOT
from odis import MD
m = mod('granny'); u = lambda a: m.u32(a) - m.base; R = set(m.relocs)
F = {int(f['rva'], 16): f for f in json.loads((ROOT / 'db/functions.json').read_text(encoding='utf-8'))['functions'] if f['m'] == 'granny'}; L = sorted(F)


def own(t):
    i = bisect.bisect_right(L, t) - 1; return L[i] if i >= 0 and t < L[i] + max(F[L[i]]['size'], 1) else None


refs = defaultdict(list)
for r in m.relocs: refs[u(r)].append(r)
lib = lambda f: bool(F[f].get('lib'))
stat = lambda f: F[f]['kind'].startswith(('static_init', 'atexit'))

# units: a run of initialisers opens a unit; the 6 initialisers of the common header (float, float, float, double, double, double) open a unit each time they occur
def units():
    out = []; i = 0; seq = [f for f in L if F[f]['kind'] == 'static_init']
    kind = lambda f: next((F[b]['size'] for b in F[f] and [own(int(c, 16)) for c in F[f].get('callees', [])] or [L[bisect.bisect_right(L, f)]] if b), 0)
    b = [F[L[bisect.bisect_right(L, f)]]['size'] for f in seq]
    for k, f in enumerate(seq):
        if b[k:k + 6] == [11, 11, 11, 23, 23, 23]: out.append(f)
    return out


U = units(); unit = lambda a: U[max(0, bisect.bisect_right(U, a) - 1)]
VT = {}
for v in m.relocs:
    if m.in_text(v) or not m.in_text(u(v)) or v - 4 not in R: continue
    col = u(v - 4)
    if m.section_of(col) != '.rdata' or m.u32(col) or col + 12 not in R: continue
    td = u(col + 12); s = []; a = v
    while a in R and m.in_text(u(a)) and (a == v or a not in refs): s.append(u(a)); a += 4
    ba = u(u(col + 16) + 12); VT[v] = (m.cstr(td + 8)[4:-2], [m.cstr(u(u(ba + 4 * i)) + 8)[4:-2] for i in range(1, m.u32(u(col + 16) + 8))], s)


def eh(f):
    """handler stub, funclets and catch blocks of an EH function from its FuncInfo"""
    out = set(); h = [u(r) for r in m.relocs_in(f, f + F[f]['size']) if m.in_text(u(r)) and F.get(u(r), {}).get('kind') == 'eh_handler']
    for x in h:
        out.add(x)
        for r in m.relocs_in(x, x + F[x]['size']):
            fi = u(r)
            if m.in_text(fi) or m.u32(fi) >> 8 != 0x193205: continue
            n, um, nt, tb = m.u32(fi + 4), u(fi + 8), m.u32(fi + 12), u(fi + 16)
            out |= {u(um + 8 * i + 4) for i in range(n) if um + 8 * i + 4 in R}
            for i in range(nt):
                nc, ha = m.u32(tb + 20 * i + 12), u(tb + 20 * i + 16); out |= {u(ha + 16 * k + 12) for k in range(nc)}
    return out


def scan(f):
    c = set(); d = set(); v = set(); q = F[f]
    for i in MD.disasm(m.read(f, q['code']), f):
        if i.mnemonic in ('call', 'jmp') and i.operands:
            o = i.operands[0]
            if o.type == 2: c.add(o.imm)
            elif o.type == 3 and o.mem.base and not o.mem.index and i.mnemonic == 'call': v.add(o.mem.disp)
    for r in m.relocs_in(f, f + q['size']):
        t = u(r); (c if m.in_text(t) else d).add(t)
    return c | eh(f), d, v


S = {f: scan(f) for f in L if not lib(f)}


RS = sorted(refs)


def tables(t, upper):
    """tables of code addresses (no vtable). lower: the words from t on that are code addresses; upper: every code address up to the next referenced address, over zeros (tables of the blitters)"""
    out = set(); a = t; k = bisect.bisect_right(RS, t); end = RS[k] if k < len(RS) else t
    if upper and not m.in_text(t): return {u(r) for r in m.relocs_in(t, max(end, t + 4)) if m.in_text(u(r))}
    while a in R and m.in_text(u(a)) and (a == t or a not in refs): out.add(u(a)); a += 4
    return out


def reach(roots, upper):
    seen = set(); W = [own(r) for r in roots]; disp = set(); vt = set(); us = set()
    while True:
        while W:
            f = W.pop()
            if f is None or f in seen: continue
            seen.add(f)
            if lib(f): continue
            c, d, v = S[f]; disp |= v; W += [own(x) for x in c]
            for t in d:
                if t in VT:
                    # a constructor or destructor of a derived class also sets the vtable of its bases: only a vtable no derived one replaces in this function counts for the lower bound
                    if upper or not any(t != z and z in VT and VT[t][0] in VT[z][1] for z in d): vt.add(t)
                else: W += [own(x) for x in tables(t, upper)]
            if (x := unit(f)) not in us and f < 0x5a000:
                us.add(x); W += [g for g in L if stat(g) and unit(g) == x and F[g]['kind'] == 'static_init']
        for t in vt: W += [own(x) for k, x in enumerate(VT[t][2]) if upper or 4 * k in disp]
        W = [w for w in W if w is not None and w not in seen]
        if not W: return seen, vt, us


def roots():
    sk = pefile.PE(data=mod('skmod').data); use = {x.name.decode() for i in sk.DIRECTORY_ENTRY_IMPORT if b'granny' in i.dll.lower() for x in i.imports}
    return [r for _, r, n in m.exports if n in use]


if __name__ == '__main__':
    n = lambda s: (len(s), sum(F[f]['size'] for f in s)); mine = [f for f in L if not lib(f)]; ex = roots(); out = {}
    print('exports used', len(ex), ' units with the common header', len(U), ' own functions', *n(mine))
    for name, up in (('lower', False), ('upper', True)):
        s, vt, us = reach([*ex, 0x3ae10], up); s = [f for f in s if not lib(f)]; out[name] = set(s)
        k = Counter(); [k.update({F[f]['kind']: F[f]['size']}) for f in s]
        print(f'{name}: {n(s)[0]} functions, {n(s)[1]} bytes, {len(us)} units; without initialisers {n([f for f in s if not stat(f)])}; bytes by kind {dict(k)}')
        print('   classes', ' '.join(sorted(VT[t][0].split('@')[0] for t in vt)))
    if '--json' in sys.argv:
        ends = {a: b for a, b in zip(U, U[1:] + [0x5a000])}
        d = {'lower': [hex(f) for f in sorted(out['lower'])], 'upper': [hex(f) for f in sorted(out['upper'])], 'units': [hex(a) for a in U]}
        Path(sys.argv[sys.argv.index('--json') + 1]).write_text(json.dumps(d))
