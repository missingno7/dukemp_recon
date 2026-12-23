"""Why the back end (C2.DLL 13.00.9044) gives a register to one value and not to another, and which decision separates a draft from the original.

  python -I tools/regs.py MODULE RVA FILE.cpp [-f CLASS::NAME] [--no-sim] [--all]     table of the values, first decision that differs, simulation (one process per simulated decision, 6 at once)
  python -I tools/regs.py MODULE RVA FILE.cpp --force LABEL=PRIORITY LABEL=REG ..     code under forced decisions against the original (diagnosis only: a forced result is never a match)
  python -I tools/regs.py MODULE RVA FILE.cpp --sweep LABEL [--sweep-below N]         every single edit of tools/search.py, sorted by the priority that LABEL gets: finds the spelling for a weight, minutes
  python -I tools/regs.py --verify [PART OF UNIT NAME]                                the rules as a prediction on all accepted functions, and wrong rules as control (about a minute)

FILE is a unit, or only the function (then it is compiled in its unit, like tools/attempt.py). -f is needed if the file has several functions or an #include.
Table: one line per value in the order of colouring. `prio` decides the order, `gain` <= 0 means "not worth a register", `original` is the register that stands in the original where ours has the value (votes of the
instructions that correspond), then the registers that were still allowed, wishes from copies, and the priority as a sum: `4x7x2` = 4 (two uses) x 7 values in the block x loop weight 2; ` - 9` = blocks it only lives through.
`>` first decision that differs, `*` others. Names: a variable, NAME~n if there are several ranges of it, tN = temporary (its expression follows), "const N".
How it works: the compiler runs in a debugger (tools/ties.py Dbg); breakpoints at the decisions of the allocator read its records. Nothing of the original is executed. Rules and evidence: docs/idioms.md, "Lane REGS".
"""
import sys, re, os, json, struct, collections, difflib, itertools, tempfile, shutil, time
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, match, ties, slots
from coff import Obj

REG = ['-', 'eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi']; ORDER = (1, 2, 3, 7, 8, 4, 6); s32 = lambda v: v - (1 << 32) if v >> 31 else v
IMUL2 = 0xc1; COPY = {1, 0x11f, 0x1dd, 0x17f, 0x181, 0x125, 0x189}


class Gr:
    """one live range of the allocator (GLOBREG)"""
    def __init__(s, **k): s.__dict__.update(k)


def bits(d, p):
    r = set(); n = 0; p = d.u32(p)
    while p and n < 4000:
        b, w, m = struct.unpack('<III', d.rd(p, 12))
        if m: r |= {b + i for i in range(32) if m >> i & 1}
        p = w; n += 1
    return r


class Tracer:
    """force: {'prio': {range number: priority}, 'pick': {range number: register}, 'cursor': {scratch pick number: register the rotation starts at}} changes decisions (diagnosis only)"""
    def __init__(s, sub, force=None): s.sub, s.force, s.t, s.out = sub, force or {}, None, {}
    def leaf(s, d, a, dep=0):
        """operand -> tuple; ('g', record address, id, colour) allocator range, ('r', n) register, ('t', symbol, id) scratch temporary, ('m', symbol, base, index, disp), ('i', value), ('o', kind)"""
        w = struct.unpack('<14I', d.rd(a, 56)); k = w[2] & 0xff
        if k == 1:
            p = w[6]
            if p < 0x10000: return ('o', k)
            h = struct.unpack('<8I', d.rd(p, 32)); t = h[1] & 0xff
            if 0x107c4a40 <= p < 0x107c4a40 + 0x58 * 0x4a: return ('r', h[7])
            if t == 2: return ('g', p, h[7], d.u32(d.u32(p + 0x10) + 0x1c) if d.u32(p + 0x10) else 0, w[4] & 15, w[5])
            return ('t', p, h[7])
        if k in (5, 6): return ('m', w[10], s.leaf(d, w[12], 1) if w[12] and not dep else None, s.leaf(d, w[13], 1) if w[13] and not dep else None, w[11])
        if k == 7: return ('i', w[6])
        if k in (2, 3, 4): return ('v', w[5], w[6], k)
        return ('o', k)
    def code(s, d, f):
        """[(block address, loop depth, [(tuple, opcode, kind, line, sources, targets)])]"""
        r = []; b = d.u32(d.u32(f + 8))
        while b:
            t, z = d.u32(b + 0x1c), d.u32(b + 0x20); T = []; n = 0
            while t and n < 20000:
                w = struct.unpack('<9I', d.rd(t, 36)); k = w[2] & 0xff; L = [[], []]
                if k in KINDS:
                    for j in (0, 1):
                        a = w[7 + j]; m = 0
                        while a > 0x10000 and m < 12: L[j].append(s.leaf(d, a)); a = d.u32(a); m += 1
                T.append((t, w[1], k, w[4] & 0xffff, L[0], L[1]))
                if t == z: break
                t = w[0]; n += 1
            r.append((b, d.rd(b + 0x72, 1)[0], T)); b = d.u32(b)
        return r
    def gr(s, d, p):
        g = s.t['live'].get(p)
        if g is None:
            w = struct.unpack('<17I', d.rd(p, 68)); y = struct.unpack('<11I', d.rd(w[0], 44)) if w[0] else (0,) * 11; n = d.u32(y[0] + 0x18) if y[0] else 0
            g = s.t['live'][p] = Gr(p=p, id=w[7], n=len(s.t['grs']), sym=w[0], kind=y[1] & 0xff, key=y[7], name=d.st(n) if n > 0x10000 else '', imm=None, cost=[], prefs0=[], ins=[], pops=[], reg=None, nbrs=(), why=None, spilled=0, prefs=[], piece=s.t['pass'] > 1, cls=None)
            if g.kind == 0xd: g.imm = s.leaf(d, y[10]) if y[10] > 0x10000 else None
            s.t['grs'].append(g)
        return g
    def look(s, d, g):
        w = struct.unpack('<17I', d.rd(g.p, 68)); g.nrefs, g.benefit, g.prio, g.ord = w[9], s32(w[16]), s32(w[3]), d.u32(g.p + 0x44); g.one = w[10] == w[13]
        return dict(prio=g.prio, benefit=g.benefit, nrefs=g.nrefs, ord=g.ord, avail=bits(d, w[8]) if w[8] else set(), prefs=s.prefs(d, w[14]))
    def prefs(s, d, p):
        r = []; n = 0
        while p and n < 20: w = struct.unpack('<3I', d.rd(p, 12)); r.append((d.u32(w[1] + 0x1c), s32(w[2]))); p = w[0]; n += 1
        return r
    # ---- events
    def color(s, d, g):
        f = g['ecx']; n = d.st(d.u32(d.u32(f) + 0x18)); s.t = None
        if s.sub != n and not (s.sub[:1] == '*' and s.sub[1:] in n): return
        s.t = s.out[n] = dict(name=n, func=f, live={}, grs=[], order=[], **{'pass': 0}, blocks={}, tmps=[], tmp={}, code0=None, code=None, off={}, spills=[], splits=[], q={}, seq=0)
    def costs(s, d, g):
        t = s.t
        if t is None: return
        t['cls'] = g['edx']; t['pass'] += 1
        if g['edx'] == 0 and t['code0'] is None: t['code0'] = s.code(d, t['func'])
    def block(s, d, g):
        t = s.t
        if t is None or t['cls']: return
        e = g['esp']; w, b = d.u32(e + 0x24), d.u32(e + 0x30); pw = g['esi']; t['blocks'][(t['pass'], b)] = (pw // w if w else 0, w)
        for p, dead in ((g['ecx'], 1), (g['edi'], 0)):
            while p:
                h = struct.unpack('<17I', d.rd(p, 68)); on = h[1] >> 16 & 0x10
                if not h[4]:
                    x = s.gr(d, p); c = s32(h[6]); x.cost.append((b, c if dead or on else None, pw // w if w else 0, w))
                p = h[5]
    def insert(s, d, g):
        t = s.t
        if t is None or t['cls']: return
        x = s.gr(d, g['ecx']); v = s.force.get('prio', {}).get(x.n)
        if v is not None: d.wr(x.p + 0xc, struct.pack('<i', v))
        q = s.look(d, x); x.ins.append(q); t['seq'] += 1; t['q'][x.p] = (q['prio'], q['ord'], t['seq'], x)
    def pop(s, d, g):
        t = s.t
        if t is None or t['cls']: return
        x = s.gr(d, g['ecx']); x.pops.append(len(t['order'])); q = s.look(d, x); x.again = len(x.pops) > 1
        q['queue'] = list(t['q'].values()); t['q'].pop(x.p, None); t['order'].append((x, q)); x.last = q
    def choose(s, d, g):
        t = s.t
        if t is None or t['cls']: return
        x = s.gr(d, g['ecx']); x.at = s.look(d, x); L = []; ids = bits(d, d.u32(g['esp'] + 4)); by = {y.id: y for y in t['live'].values()}
        for i in ids:
            y = by.get(i)
            if y is None or y.reg: 
                p = d.u32(0x107ac5b8 + 4 * (i & 0x3ff)); n = 0
                while p and d.u32(p + 0x1c) != i and n < 99: p = d.u32(p + 0x2c); n += 1
                if not p: continue
                y = s.gr(d, p)
            L.append((y, s.look(d, y)))
        x.nbrs = L; W = collections.Counter(); why = collections.defaultdict(list)
        for y, q in L:
            if q['benefit'] <= 0: continue
            for r, c in q['prefs']:
                if r in q['avail']: W[r] += c; why[r].append((c, y, 'prefers'))
            if len(q['avail']) == 1: r, = q['avail']; W[r] += 100 * q['benefit']; why[r].append((100 * q['benefit'], y, 'last'))
        for r, c in x.at['prefs']: W[r] -= c; why[r].append((-c, x, 'own'))
        x.weights, x.why = W, why; a = [r for r in ORDER if r in x.at['avail']]; x.predict = min(a, key=lambda r: (W[r], ORDER.index(r))) if a else None
    def pick(s, d, g):
        t = s.t
        if t is None or t['cls']: return
        x = s.gr(d, d.u32(g['esp'] + 0x10)); r = g['edi']; v = s.force.get('pick', {}).get(x.n)
        if v and v != r and v in x.at['avail']: x.reg = v; return dict(edi=v, ecx=v)
        x.reg = r
    def spill(s, d, g):
        t = s.t
        if t is None or t['cls']: return
        x = s.gr(d, g['edx']); x.spilled += 1; t['spills'].append((x, len(t['order'])))
    def retire(s, d, g):
        if s.t is not None: s.t['live'].pop(g['ecx'], None); s.t['q'].pop(g['ecx'], None)
    def done(s, d, g):
        t = s.t
        if t is None: return
        t['code'] = s.code(d, t['func']); t['live0'] = dict(t['live']); t['ebp'] = d.u32(t['func'] + 0x64)
    def assign(s, d, g):
        t = s.t
        if t is None: return
        p, i = g['ebp'], g['ebx']; ty = d.u16(g['edi'] + 0xa)
        if ty >> 12 not in (1, 2, 6): return
        v = s.force.get('cursor', {}).get(len(t['tmps']))
        if v: d.wr(0x107b1418, struct.pack('<I', 0x107c49d4 + 4 * v - 4))
        m = struct.unpack('<9I', d.rd(0x107b12e8, 36)); pre = d.u32(p + 0x2c); pre = pre and d.u32(pre + 0x1c); cur = d.u32(d.u32(0x107b1418)); byte = d.rd(p + 5, 1)[0] >> 7
        ok = {r for r in ORDER if i not in bits(d, d.u32(0x107b11c0 + 4 * r)) and (r < 6 or not byte)}; fr = {r for r in ORDER if not m[r]}
        rot = [1, 2, 3, 1, 2]; k = cur - 1 if 0 < cur < 4 else 0; cand = [r for r in rot[k:k + 3] if r in ok and r in fr]
        if pre and pre < 9 and pre in ok and pre in fr: w = pre, 'copy'
        elif cand: w = cand[0], 'rotation'
        else: w = next((r for r in ORDER if r in ok and r in fr), None), 'first fit'
        t['tmps'].append(dict(p=p, id=i, tup=d.u32(g['esp'] + 0x14), pref=pre, cursor=cur, ok=ok, free=fr, predict=w[0], how=w[1], reg=None)); t['tmp'][p] = t['tmps'][-1]
    def take(s, d, g):
        t = s.t
        if t is None: return
        x = t['tmp'].get(g['edx'])
        if x and x['reg'] is None: x['reg'] = g['ecx']
    def emit(s, d, g):
        t = s.t
        if t is None or g['esi'] != t['func']: return
        b = d.u32(d.u32(t['func'] + 8)); o = 0; p = d.u32(b + 0x1c); n = 0; t['off'] = {}
        while p and n < 30000: w = struct.unpack('<5I', d.rd(p, 20)); l = w[4] >> 16 & 0xff if 0xc <= w[2] & 0xff <= 0x11 else 0; t['off'][p] = (o, l); o += l; p = w[0]; n += 1
        t['end'] = o; s.t = None
    def bps(s):
        return {0x1073122d: s.color, 0x10707a0b: s.costs, 0x10707b73: s.block, 0x10708a6e: s.insert, 0x107314e2: s.pop, 0x10709937: s.choose, 0x10709a90: s.pick, 0x10742cfa: s.spill,
                0x107068f2: s.retire, 0x1070cc09: s.done, 0x1070c37d: s.assign, 0x1070c669: s.take, 0x107170d1: s.emit}


KINDS = set(range(1, 0x19))
def trace(text, flags, include, sub, force=None):
    """(object file bytes, {function: trace})"""
    T = Tracer(sub, force); d = Path(tempfile.mkdtemp())
    try:
        (d / 'v.cpp').write_text(text, encoding='latin1'); log = ties.Dbg().go([*flags, 'v.cpp'], d, tuple(Path(x) for x in include), T.bps())
        o = d / 'v.obj'
        if not o.exists(): raise SystemExit(log[-1500:])
        return o.read_bytes(), T.out
    finally: shutil.rmtree(d, ignore_errors=True)


# ---- the rules in Python, checked against what the compiler did
def costs(op, S, D):
    """ranges of an instruction, each with its cost: 2 per use and definition; the definition of `add x, y` costs nothing if it could be `add [x], y`"""
    if op in (0x264, 0x265): return [(o, 0) for o in S + D if o[0] == 'g']
    if op in (0x2b5, 0x2b6): return []
    r = [(o, 2) for o in S if o[0] == 'g']
    for o in D:
        if o[0] == 'g': free = o[4] and op != IMUL2 and not (len(S) > 1 and (S[1][0] == 'm' or S[1][0] == 'v' and S[1][3] == 2)) and (not S or S[0][0] != 'g' or S[0][5] == o[5]); r.append((o, 0 if free else 2))
    return r


def priorities(t, pressure=True, loops=True):
    """priority of every range of the first pass from the code alone: per block 2 * uses * P * w, minus P * w where it only lives through"""
    refs = collections.defaultdict(collections.Counter); w = {}; P = {}; one = {g.p: g for g in t['grs'] if not g.piece}
    for b, dep, T in t['code0']:
        w[b] = 1 << dep if loops else 1
        for u, op, k, l, S, D in T:
            for o, c in costs(op, S, D): refs[b][o[1]] += c
        P[b] = len(refs[b]) if pressure else 1
    r = {}
    for p, g in one.items():
        n = 0
        for b, c, *_ in g.cost: n += (refs[b][p] if p in refs[b] else -1) * P.get(b, 0) * w.get(b, 1)
        r[p] = n
    return r


def check(t, order=ORDER):
    """Counter of right and all decisions: priority, order, register, scratch"""
    c = collections.Counter(); bad = []; pr = priorities(t) if t['code0'] else {}
    for g in t['grs']:
        if g.piece or not g.ins or g.kind == 0xd: continue
        c['prio all'] += 1; z = pr.get(g.p) == g.ins[0]['prio']; c['prio'] += z
        if not z: bad.append(f"prio {g.name}#{g.n} {pr.get(g.p)} {g.ins[0]['prio']} {[(hex(b), k, P, w) for b, k, P, w in g.cost]}")
    for x, q in t['order']:
        if q.get('again'): continue
        m = max(q['queue'], key=lambda z: z[:3], default=None)
        if m is None or x.p not in {z[3].p for z in q['queue']}: continue
        c['order all'] += 1; c['order'] += m[3] is x
        if m[3] is not x: bad.append(f'order {x.name}#{x.n} {q["prio"]} expected {m[3].name}#{m[3].n} {m[:3]}')
    for g in t['grs']:
        if g.reg: c['reg all'] += 1; c['reg'] += g.predict == g.reg
        if g.reg and g.predict != g.reg: bad.append(f'reg {g.name}#{g.n} {REG[g.reg]} expected {g.predict}')
    for x in t['tmps']:
        if x['reg'] is None: continue
        c['tmp all'] += 1; c['tmp'] += x['predict'] == x['reg']
        if x['predict'] != x['reg']: bad.append(f'tmp {x}')
    return c, bad


def wrong(t):
    """the same decisions under rules that are wrong on purpose: {rule: Counter of right and all}"""
    r = collections.defaultdict(collections.Counter)
    for n, k in (('priority without the number of values', dict(pressure=False)), ('priority without loop weight', dict(loops=False))):
        pr = priorities(t, **k) if t['code0'] else {}
        for g in t['grs']:
            if not (g.piece or not g.ins or g.kind == 0xd): r[n]['all'] += 1; r[n]['right'] += pr.get(g.p) == g.ins[0]['prio']
    for x, q in t['order']:
        if q.get('again') or x.p not in {z[3].p for z in q['queue']}: continue
        for n, k in (('order: ties the other way', lambda z: (z[0], -z[1], -z[2])), ('order: by gain', lambda z: (z[3].ins[-1]['benefit'], z[1], z[2])), ('order: of definition', lambda z: -z[1])): r[n]['all'] += 1; r[n]['right'] += max(q['queue'], key=k)[3] is x
    for g in t['grs']:
        if g.reg and getattr(g, 'at', None):
            a = [z for z in ORDER if z in g.at['avail']]; r['register: first free one, no wishes']['all'] += 1; r['register: first free one, no wishes']['right'] += bool(a) and a[0] == g.reg
            b = [z for z in (1, 2, 3, 4, 7, 8, 6) if z in g.at['avail']]; n = 'register: ebx before esi'; r[n]['all'] += 1; r[n]['right'] += bool(b) and min(b, key=lambda z: (g.weights[z], b.index(z))) == g.reg
    for x in t['tmps']:
        if x['reg'] is not None: a = [z for z in ORDER if z in x['ok'] and z in x['free']]; r['scratch: first free one']['all'] += 1; r['scratch: first free one']['right'] += bool(a) and a[0] == x['reg']
    return r


# ---- against the original
FAM = {n: r for r, l in {1: 'eax ax al ah', 2: 'ecx cx cl ch', 3: 'edx dx dl dh', 4: 'ebx bx bl bh', 6: 'ebp bp', 7: 'esi si', 8: 'edi di'}.items() for n in l.split()}; TOK = re.compile(r'\b(?:e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp)\b')


class Draft:
    """a draft at its place in the unit, compiled with changed decisions as often as wanted"""
    def __init__(s, module, rva, file, name='', extra=()):
        import attempt
        s.module, s.rva, p = module, rva, Path(file).resolve(); t = p.read_text(encoding='latin1'); s.name = name
        U = {(u['module'], u['src']): u for q in (cc.ROOT / 'config').glob('units*.json') for u in json.loads(q.read_text())['units']}; rel = p.relative_to(cc.ROOT.resolve()).as_posix() if p.is_relative_to(cc.ROOT.resolve()) else ''
        u = U.get((module, rel))
        if u or '#include' in t and not name.startswith('+'):
            s.text = t; s.flags = match.PROFILES['exe' if module == 'prism3d' else (u or {}).get('profile', 'dll')] + ((u or {}).get('flags', []) if u or module == 'prism3d' else ['-GX']); s.include = (p.parent, cc.ROOT / 'src', cc.ROOT / 'src/include')
            if not name: raise SystemExit('the file has several functions: -f CLASS::NAME')
        else: s.text, T = attempt.placed(module, rva, p, name); s.flags, s.include = T.flags, T.include; s.name = name or T.title
        s.flags = list(s.flags) + list(extra); s.lines = s.text.replace('\r\n', '\n').split('\n'); s.full = None
    def run(s, force=None):
        """(comparison of attempt.py, trace)"""
        import attempt
        o, R = trace(s.text, s.flags, s.include, s.full or '*' + s.name.split('::')[-1].lstrip('~'), force); res = attempt.measure(Obj(o), s.module, s.rva, s.name)
        if isinstance(res, str): raise SystemExit(res)
        n = res[0]['name'].split(' ')[0]; t = R.get(n) or next((v for k, v in R.items() if n.endswith(k) or k in n), None)
        if t is None: o, R = trace(s.text, s.flags, s.include, n, force); t = R.get(n)
        s.full = n; return res, t


def score(res):
    r, sm, A, B = res; return r['diff'] if r['size'] == r['ours'] else r['size'], round(1 - r['agree'], 4)


def masked(L): return [re.sub(r'\[(esp|ebp) [+-] \w+\]', '[esp]', TOK.sub(lambda m: 'R' + str(len(m[0])), x[0])) for x in L]


def votes(t, res):
    """what register of the original stands where ours has the range: g.votes, x['votes']; also the uses of every range: g.uses = [(line, 'def'/'use'/'base'/'index')]"""
    r, sm, A, B = res; X, Y = masked(A), masked(B); at = lambda x: int(x[1].split()[0], 16); pair = {}
    for a, b, n in difflib.SequenceMatcher(None, X, Y, False).get_matching_blocks():
        for k in range(n): pair[at(B[b + k])] = (A[a + k][1], B[b + k][1])
    who = {}
    for g in t['grs']: g.votes = collections.Counter(); who.setdefault(g.id, []).append(g)
    for x in t['tmps']: x['votes'] = collections.Counter(); x['line'] = 0
    live = {p: g for p, g in t['live0'].items()}; t['miss'] = 0
    for b, dep, T in t['code']:
        for u, op, k, line, S, D in T:
            if u not in t['off'] or not t['off'][u][1]: continue
            q = pair.get(t['off'][u][0]); roles = []
            def name(o, role):
                if o[0] == 'g' and o[1] in live: roles.append((live[o[1]], o[3], role))
                elif o[0] == 't' and o[1] in t['tmp']: x = t['tmp'][o[1]]; roles.append((x, x['reg'], role)); x['line'] = x['line'] or line
            for o in D: name(o, 'def') if o[0] != 'm' else [name(z, 'mem') for z in o[2:4] if z]
            for n, o in enumerate(S):
                if o[0] == 'm': [name(z, 'mem') for z in o[2:4] if z]
                elif not any(o[1:3] == z[1:3] for m in S + D if m[0] == 'm' for z in m[2:4] if z) or n == 0: name(o, 'use')
            if q is None: t['miss'] += bool(roles); continue
            o, m = q[0].split(' ; ')[0], q[1].split(' ; ')[0]; o, m = o[5:], m[5:]
            f = lambda s: [(FAM[z[0]], '[' in s[:z.start()] and ']' not in s[s.rindex('['):z.start()] if '[' in s[:z.start()] else False) for z in TOK.finditer(s)]
            a, b2 = f(o), f(m)
            if len(a) != len(b2): continue
            for x, reg, role in roles:
                pos = [n for n, (z, mem) in enumerate(b2) if z == reg and mem == (role == 'mem')]
                others = {id(y) for y, z, w in roles if z == reg and (w == 'mem') == (role == 'mem')}
                if len(others) > 1 and len(pos) > 1: pos = pos[:1] if role == 'def' else pos[1:]
                for n in pos: (x.votes if isinstance(x, Gr) else x['votes'])[a[n][0]] += 1


def text(d, t, n): return ' '.join(d.lines[n].split())[:60] if 0 <= n < len(d.lines) else ''


def label(t, g):
    if g.name: return g.name.lstrip('_') + (f"~{g.n}" if g.piece or sum(x.name == g.name and bool(x.cost) for x in t['grs']) > 1 else '')
    if g.kind == 0xd: return f"const {s32(g.imm[1]) if g.imm and g.imm[0] == 'i' else '?'}~{g.n}"
    return f't{g.n}'


def describe(t, g, dep=0):
    """the expression a temporary holds, from its first definition"""
    byp = {x.p: x for x in t['grs'] if not x.piece}; tmpdef = {}
    for b, _, T in t['code0']:
        for u, op, k, l, S, D in T:
            for o in D: o and o[0] == 't' and tmpdef.setdefault(o[1], (op, S))
    def opnd(o, n):
        if o[0] == 'g': return label(t, byp[o[1]]) if o[1] in byp else '?'
        if o[0] == 'r': return REG[o[1]] if o[1] < 9 else 'st'
        if o[0] == 'i': return str(s32(o[1]))
        if o[0] == 'm': return '[' + ' + '.join([opnd(z, n) for z in o[2:4] if z] + ([hex(o[4])] if 0 < o[4] < 0x80000 else [])) + ']'
        if o[0] == 't': return ins(*tmpdef[o[1]], n + 1) if o[1] in tmpdef and n < 3 else 't'
        return 'mem' if o[0] == 'v' else o[0]
    def ins(op, S, n):
        a = [opnd(o, n) for o in S if o[0] != 'o'][:2 if op not in (1, 0x12, 0x264) else 1]; return a[0] if op in (1, 0x264) and a else '&' + a[0][1:-1] if op == 0x12 and a and a[0][0] == '[' else f"{OPS.get(op, f'op{op:x}')}({', '.join(a)})"
    for b, _, T in t['code0']:
        for u, op, k, l, S, D in T:
            if any(o[0] == 'g' and o[1] == g.p for o in D) and not g.piece: return ins(op, S, 0), l
    return '', 0


OPS = {0xc: 'add', 0xe: 'call', 0x2d: 'add', 0x2f: 'cmp', 0x2a: 'shl', 0x30: 'or', 0x32: 'sub', 0x21: 'inc', 0x1e: 'dec', 0xa3: 'imul', 0xc1: 'imul', 6: 'imul', 0xca: 'test'}


def terms(g):
    """the priority as a sum: cost x P x w for every block"""
    a = collections.Counter(); neg = 0
    for b, c, P, w in g.cost:
        if c is None: neg += P * w
        else: a[(c, P, w)] += 1
    return ' + '.join((f'{n}*' if n > 1 else '') + f'{c}x{P}' + (f'x{w}' if w > 1 else '') for (c, P, w), n in a.items()) + (f' - {neg}' if neg else '')


def want(v): return v.most_common(1)[0][0] if v else None


def report(d, res, t, out=print, whatif=True, jobs=6, full=False):
    votes(t, res); r = res[0]
    out(f"{r['name'][:100]}: {r['ours']}/{r['size']} bytes, {r['diff']} differ, agree {r['agree']:.3f}")
    c, bad = check(t); out('rules against this compile: ' + ', '.join(f"{b} {c[a]}/{c[a + ' all']}" for a, b in (('prio', 'priority'), ('order', 'order'), ('reg', 'register'), ('tmp', 'scratch'))))
    out('\nvalues in the order in which they get a register (priority = sum over blocks of 2*uses x P x loop weight, minus P x weight where it only lives through; P = values used in the block)')
    first = None; seen = set()
    for k, (x, q) in enumerate(t['order']):
        w = want(x.votes); e, l = describe(t, x); lost = x.reg is None
        x.want = w; tag = ' ' if w is None or lost or w == x.reg else '*'
        if tag == '*' and first is None and x.votes[w] >= 1: first = (k, x); tag = '>'
        if x.n in seen and lost: continue
        seen.add(x.n); av = ' '.join(REG[r] for r in ORDER if r in q['avail']); pf = ' '.join(f'{REG[r]}{-c:+d}' for r, c in x.last['prefs'])
        out(f"{tag}{k:3} {label(t, x):18.18} prio {q['prio']:5} gain {q['benefit']:4} def {q['ord']:4} {'got ' + REG[x.reg] if x.reg else 'no reg'} {'original ' + ' '.join(f'{REG[r]}:{n}' for r, n in x.votes.most_common()) if x.votes else '':22} | {av}{' | copy of ' + pf if pf else ''} | {terms(x)[:90]}{' | ' + e[:60] + f' line {l}' if e and not x.name else ''}")
    out('\nscratch registers (rotation eax, ecx, edx) that differ:'); n = 0; f2 = None
    for k, x in enumerate(t['tmps']):
        w = want(x['votes'])
        if w and x['reg'] and w != x['reg']:
            f2 = f2 or (k, x); n += 1
            if n <= 6: out(f"  pick {k} line {x['line']}: got {REG[x['reg']]} ({x['how']}, rotation at {REG[x['cursor']] if x['cursor'] < 9 else '?'}), original {' '.join(f'{REG[r]}:{c}' for r, c in x['votes'].items())}")
    out(f'  {n} of {len(t["tmps"])}')
    if first: explain(d, t, *first, out)
    return first, f2


def explain(d, t, k, x, out):
    w = x.want; out(f"\nfirst decision that differs: {label(t, x)} got {REG[x.reg]}, the original has {REG[w]}")
    q = t['order'][k][1]; mine = {c[0] for c in x.cost}
    def worth(*L):
        for z in L:
            u = sorted({(P, w_) for b, c, P, w_ in z.cost if P and c is not None}, key=lambda v: -v[0] * v[1])[:8]; v = sorted({(P, w_) for b, c, P, w_ in z.cost if P and c is None}, key=lambda v: -v[0] * v[1])[:8]
            out(f"    one use of {label(t, z)} is worth " + ', '.join(str(2 * P * w_) for P, w_ in u) + (' in its own blocks; ' + ', '.join(str(3 * P * w_) for P, w_ in v) + ' in a block it now only lives through' if v else ''))
    def before(a, qa, b, qb):
        """what makes b stand before a"""
        m = qa['prio'] - qb['prio']; tie = qb['ord'] > qa['ord']
        return f"{label(t, b)} (priority {qb['prio']}) comes before {label(t, a)} ({qa['prio']}) if it gains {m if tie else m + 1} or {label(t, a)} loses it" + (f'; equal priority is enough, its definition stands first (def {qb["ord"]} > {qa["ord"]})' if tie else f'; with equal priority {label(t, a)} still stands first (def {qa["ord"]} >= {qb["ord"]})')
    if w in q['avail']:
        L = [(y, p) for y, p in t['order'][k + 1:] if y.reg and y.votes and want(y.votes) == x.reg and mine & {c[0] for c in y.cost}]
        for r in (x.reg, w): out(f"  weight of {REG[r]}: {x.weights[r]}" + ''.join(f"; {c:+d} {'copy with it' if s == 'own' else label(t, y) + (' prefers it' if s == 'prefers' else ' has nothing else left')}" for c, y, s in x.why.get(r, ())))
        H = [y for c, y, z in x.why.get(w, ()) if z == 'last']
        if H: out(f"  {REG[w]} is kept for " + ', '.join(label(t, y) for y in H[:6]) + f': in the original they do not live beside {label(t, x)}, have another register left, or had theirs before')
        if L: y, p = L[0]; out(f"  {REG[w]} was free too, but {REG[x.reg]} is first in the order eax ecx edx esi edi ebx ebp. In the original {REG[x.reg]} holds {label(t, y)}: it had its register before {label(t, x)}.\n  {before(x, q, y, p)}"); worth(x, y)
        else: out(f"  {REG[w]} was free too: only a wish (copy to or from a value in {REG[w]}, or a neighbour that wants {REG[x.reg]}) or a value that is missing here and holds {REG[x.reg]} turns it (lowest weight, then eax ecx edx esi edi ebx ebp)")
        return
    taken = [(y, p) for y, p in t['order'][:k] if y.reg == w and mine & {c[0] for c in y.cost}]
    for y, p in taken: out(f"  {REG[w]} went to {label(t, y)} before. {before(y, p, x, q)}"); worth(x, y)
    if not taken: out(f"  {REG[w]} was never allowed: it is destroyed or fixed while the value lives (call, shift count, division, byte value), or taken at its definition")


def job(a):
    d, force = a
    try: res, t = d.run(force); return score(res), force
    except BaseException as e: return (1 << 30, 1), force


def simulate(d, res, t, out=print, jobs=6, limit=90):
    """changes single decisions in the compiler and looks whether the code comes nearer to the original"""
    base = score(res); L = []; first = {g.n: q for g, q in reversed(t['order'])}; O = [g for g, _ in t['order'] if g.reg]; O = list(dict.fromkeys(O))
    pick = {g.n: want(g.votes) for g in O if g.votes and want(g.votes) != g.reg}
    if pick: L.append(('all values get the register of the original', {'pick': {g.n: want(g.votes) for g in O if g.votes}}))
    for n, r in pick.items(): L.append((f'{label(t, next(g for g in O if g.n == n))} gets {REG[r]}', {'pick': {n: r}}))
    name = lambda g: label(t, g); P = lambda g: first[g.n]['prio']; bad = [g for g in O if g.n in pick]; done = set()
    for x in bad:
        near = [y for y in O if y is not x]; near.sort(key=lambda y: (y not in bad, abs(P(y) - P(x))))
        for y in near:
            v = P(y) + 1 if P(y) >= P(x) else P(y) - 1; k = (x.n, v)
            if k in done: continue
            done.add(k); L.append((f"{name(x)} {'before' if v > P(x) else 'behind'} {name(y)} (priority {P(x)} -> {v})", {'prio': {x.n: v}}))
        for y in O:
            if y.reg == pick[x.n] and P(y) >= P(x) and {c[0] for c in y.cost} & {c[0] for c in x.cost} and (y.n, P(x) - 1) not in done: done.add((y.n, P(x) - 1)); L.append((f"{name(y)} behind {name(x)} (priority {P(y)} -> {P(x) - 1})", {'prio': {y.n: P(x) - 1}}))
    for k, x in enumerate(t['tmps']):
        w = want(x['votes'])
        if w and w != x['reg']:
            for c in (1, 2, 3): c != x['cursor'] and L.append((f"rotation stands at {REG[c]} instead of {REG[x['cursor']] if x['cursor'] < 9 else '?'} at scratch pick {k} (line {x['line']})", {'cursor': {k: c}}))
            break
    L = L[:limit]
    if not L: out('\nno register differs where the instructions correspond'); return []
    with ProcessPoolExecutor(jobs) as ex: R = list(ex.map(job, [(d, f) for _, f in L]))
    out(f'\nsimulation: one decision changed inside the compiler (bytes that differ, share of instructions that differ; now {base[0]}, {base[1]:.3f}); 0 = this is the whole cause')
    Z = sorted(zip([r[0] for r in R], [n for n, _ in L], [f for _, f in L]), key=lambda z: z[0])
    for s, n, f in Z[:12]:
        if s < base or n.startswith('all'): out(f"  {s[0]:5} {s[1]:.3f}  {n}")
    if not any(z[0] < base for z in Z): out('  nothing brings the code nearer: the live ranges or the instructions differ, not the choice of a register')
    return Z


def unit(a):
    """rules and wrong rules for the accepted functions of one unit"""
    module, src, flags, names = a; p = cc.ROOT / src
    try: o, R = trace(p.read_text(encoding='latin1'), flags, (p.parent, cc.ROOT / 'src', cc.ROOT / 'src/include'), '*')
    except BaseException as e: return module, src, repr(e)[:300]
    return module, src, {n: (check(t), wrong(t)) for n, t in R.items() if n in names or n.lstrip('_') in names}


def verify(part=''):
    names = collections.defaultdict(set); have = set()
    for k, v in json.loads((cc.ROOT / 'config/accepted.json').read_text()).items(): names[k.split(':')[0], v['unit']].add(v['name'])
    U = [(u['module'], u['src'], match.PROFILES[u.get('profile', 'exe' if u['module'] == 'prism3d' else 'dll')] + u.get('flags', []), names[u['module'], u['src']]) for q in sorted((cc.ROOT / 'config').glob('units_*.json')) for u in json.loads(q.read_text())['units'] if u['src'].endswith('.cpp')]
    U = [u for u in U if part in u[1] and u[3]]; tot = collections.Counter(); M = collections.defaultdict(collections.Counter); W = collections.defaultdict(collections.Counter); F = collections.Counter(); bad_ = []
    with ProcessPoolExecutor(6) as ex:
        for module, src, R in ex.map(unit, U):
            if isinstance(R, str): print('NOT READ', src, R); continue
            for n, ((c, bad), wr) in R.items():
                if (module, n) in have or not sum(c.values()): continue
                have.add((module, n)); tot += c; M[module]['all'] += 1; M[module]['right'] += not bad; bad_ += [(n, b) for b in bad[:1]]
                for k, v in wr.items(): W[k] += v; F[k] += v['right'] == v['all']; F[k, 'all'] += 1
    print('accepted functions with at least one decision, all decisions predicted: ' + ', '.join(f"{m} {c['right']}/{c['all']}" for m, c in sorted(M.items())) + f"; together {sum(c['right'] for c in M.values())}/{sum(c['all'] for c in M.values())}")
    for k, n in (('prio', 'priority'), ('order', 'order'), ('reg', 'register'), ('tmp', 'scratch')): print(f"  {n:9} {tot[k]}/{tot[k + ' all']}")
    print('wrong rules on the same functions (decisions right, functions without a miss):')
    for k, v in W.items(): print(f"  {k:40} {v['right']}/{v['all']} = {v['right'] / v['all']:.1%}   {F[k]}/{F[k, 'all']}")
    for n, b in bad_[:12]: print('  miss', n[:60], b[:200])


def moved(a):
    """one edit of --sweep: (score, size, priority of the label)"""
    d, text, lab = a; d.text = text
    try: res, t = d.run(); P = {k: q['prio'] for g, q in reversed(t['order']) if not g.piece for k in (g.name.lstrip('_'), describe(t, g)[0] if not g.name else '', label(t, g)) if k}; return score(res), res[0]['ours'], P.get(lab)
    except BaseException: return (1 << 30, 1.), 0, None


def sweep(a, d, f, lab, below, out=print):
    import search
    T = search.Target(a[0], int(a[1], 16), a[2], f, None)
    with ProcessPoolExecutor(6) as ex:
        S = search.Search(T, ex, 6, 600, 1); S.begin(); E = [(k, p, x) for x, (k, p) in search.Edits(T.start, S.types, S.know).all().items()]; full = lambda x: T.text[:T.a] + x + T.text[T.b:]
        R = list(ex.map(moved, [(d, full(x), lab) for x in [T.start] + [e[2] for e in E]], chunksize=4))
    base, R = R[0], R[1:]; out(f'{len(E)} edits; {lab} has priority {base[2]} now, score {base[0]}; how often each priority: {dict(collections.Counter(r[2] for r in R).most_common(12))}'); show = lambda e: e[0] + ' ' + ' ; '.join(f'{" ".join(T.start[x:y].split())[:70]!r} -> {" ".join(n.split())[:110]!r}' for x, y, n in e[1][:3])
    for t, L in ((f'edits that move {lab}', sorted((z for z in zip(R, E) if z[0][2] is not None and z[0][2] != base[2] and (below is None or z[0][2] <= below)), key=lambda z: (abs(z[0][2] - base[2]), z[0][0]))[:60]), ('best scores', sorted(zip(R, E), key=lambda z: z[0][0])[:12])):
        out(t + ' (priority, score, size)')
        for r, e in L: out(f'  {r[2]} {r[0]} {r[1]}  {show(e)}')


def main(a):
    if not a or a[0] in ('-h', '--help'): print(__doc__); return 0
    if a[0] == '--verify': return verify(*a[1:2])
    val = lambda o: a.pop(a.index(o) + 1) if o in a else ''
    f, lab, low = val('-f'), val('--sweep'), val('--sweep-below'); opt = {x for x in a if x[:2] == '--'}; force = [x for x in a if '=' in x and '--force' in opt]; a = [x for x in a if x != '-f' and x[:2] != '--' and x not in force]
    d = Draft(a[0], int(a[1], 16), a[2], f, a[3:])
    if lab: return sweep(a, d, f, lab, int(low) if low else None)
    res, t = d.run()
    if force:
        import attempt
        G = {label(t, g): g.n for g, _ in t['order']}; F = collections.defaultdict(dict)
        for x in force: k, v = x.rsplit('=', 1); F['pick' if v in REG else 'prio'][G[k]] = REG.index(v) if v in REG else int(v)
        res, t = d.run(F); print(f'FORCED {" ".join(force)} (no match, whatever the numbers say)'); print("%d/%d bytes, %d differ, agree %.3f" % tuple(res[0][k] for k in ("ours", "size", "diff", "agree"))); attempt.show(res, 0); return 0
    report(d, res, t)
    if '--no-sim' not in opt: simulate(d, res, t)
    return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
