"""Stack slots of one function: the compiler's own table, a simulation of how it orders it, and what would give the original's order.

  python -I tools/slots.py FILE.cpp [-f NAME] [--exe] [-Iextra or other flags]     table of a file or unit (flags of the unit if FILE is one)
  python -I tools/slots.py MODULE RVA FILE.cpp [-f NAME] [--refs] [--pairs] [--deep] [--all] [--want N=OFFSET]  the same (FILE may be only the function, like tools/search.py) and the comparison with the original
  python -I tools/slots.py --verify FILE.cpp ...                                    only compares simulation and compiler, for every function of the files

Rule (PROVEN in C2.DLL 0x10713312, 0x1074764f, 0x1074855e, 0x1076fc94): docs/idioms.md, "Stack slots".
Columns: made = place before the second sort; list = place in the list of variables (size up, uses down, then who reached that count first); uses = operands that name the variable, before equal tails are merged;
line = source line (counted from the line of the function) of the last use, which decides ties; t = temporary of the code generator, $T = temporary of the front end (result of a call, argument); off = offset from the stack pointer on entry; want = place in the original.
--refs lists every counted use, the basic blocks, and what overlaps what. --pairs lists the operands that lie elsewhere in the original. --deep also tries pairs of changes.
--want N=-0x60 corrects the place of variable N where the mapping (majority of its operands) went wrong."""
import sys, json, re, collections, difflib, itertools
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from c2dbg import Dbg, C
import cc, match

T_, N_, FIRST = 0x107b15e8, 0x107b15e4, 0x107b15f4


def bits(d, p):
    """bit set of the compiler: list of (base, next, 32 bits)"""
    r = set(); p = d.u32(p); n = 0
    while p and n < 4000:
        b, w, m = d.u32(p), d.u32(p + 4), d.u32(p + 8); r |= {b + i for i in range(32) if m >> i & 1}; p = w; n += 1
    return r


def slots(src, flags, include, sub):
    """{function: dict(syms=[in list order], refs=[(symbol, offset, line, A address / L load / S store, block)], table=[slots after the sort], ...)}"""
    out = {}; cur = [None]
    def begin(d, g):
        n = d.st(d.u32(d.u32(g['ecx']) + 0x18)); cur[0] = out.setdefault(n, {'refs': [], 'name': n, 'off': {}}) if sub in n else None
    def use(d, g):
        if cur[0] is None: return
        o = g['ebp']; k = d.rd(o + 8, 1)[0]; a = d.u32(o + (0x28 if k in (5, 6) else 0x14)); s = g['ecx']; cur[0]['refs'].append((s, C.c_int(d.u32(a + 0x24)).value if a != s and d.u32(a + 8) == s else 0, d.u32(g['ebx'] + 16) & 0xffff, 'A' if k in (3, 5) else 'LS'[d.u32(g['esp'] + 0x18) == 1], g['esi']))
    def entry(d, g):
        c = cur[0]
        if c is None: return
        f = g['ecx']; c['ebp'] = d.u32(f + 0x44) == 0x107c4c50; c['nojoin'] = bool(d.u32(f + 0x64) & 0x40) or C.c_int(d.u32(f + 0x28)).value > 0; c['syms'] = []; p = d.u32(0x107b15fc); X = d.u32(0x107b15ec); n = d.u32(0x107b15f8)
        while p:
            k = d.u32(p + 0x38); t = d.rd(p + 4, 1)[0]; q = d.u32(p) and d.u32(d.u32(p) + 0x18)
            c['syms'].append(dict(p=p, i=k, type=t, name='t' if t == 3 else d.st(q) if q > 0x10000 and d.st(q) else '$T', size=d.u32(p + 0x20), uses=d.u32(p + 0x34), hit=bits(d, d.u32(X + 4 * k)) | (set(range(n)) if d.rd(p + 6, 1)[0] & 4 else set())))
            p = d.u32(p + 0x2c)
    def table(d, g):
        if cur[0] is None: return
        b = d.u32(T_); cur[0]['table'] = [(bits(d, d.u32(b + 24 * i)), d.u32(b + 24 * i + 8), d.u32(b + 24 * i + 12)) for i in range(d.u32(N_))]
    def place(d, g):
        if cur[0] is not None: cur[0]['off'][g['esi']] = C.c_int(g['eax']).value
    Dbg().run(src, list(flags), {0x1070dc44: begin, 0x10713312: use, 0x1074764f: entry, 0x10747713: table, 0x107479fd: place}, include)
    return {k: v for k, v in out.items() if 'table' in v}


# ---- the same in Python
EBP = [False]                                                                  # frame pointer of the function under examination


def order(syms, seq):
    """list order from the uses in the order of the code"""
    L = []; n = collections.Counter(); size = {s['i']: s['size'] for s in syms}
    for i in seq:
        n[i] += 1
        if n[i] == 1: L.insert(next((k for k, x in enumerate(L) if size[x] > size[i]), len(L)), i)
        else:
            k = L.index(i); L.pop(k)
            while k and size[L[k - 1]] == size[i] and n[L[k - 1]] < n[i]: k -= 1
            L.insert(k, i)
    return L, n


def assign(L, S, uses, c):
    """slots before the second sort: [[members], size, uses]; number of parameter slots; bytes"""
    P = [i for i in L if S[i]['type'] == 5]; V = [i for i in L if S[i]['type'] != 5]; tab = [[[i], S[i]['size'] + 3 & ~3, 0] for i in P]; total = 0; np = len(P); joined = 0
    hit = lambda i, t: any(i in S[j]['hit'] or j in S[i]['hit'] for j in t[0])
    def make(i, lo):
        for k in range(len(tab) - 1, lo - 1, -1):
            t = tab[k]
            if S[i]['size'] <= 2 * t[1] and not hit(i, t):
                t[0].append(i); t[2] += uses[i]; g = max(0, S[i]['size'] - t[1]); t[1] += g; return g
        tab.append([[i], S[i]['size'], uses[i]]); return S[i]['size']
    for i in V:
        t = next((t for t in tab[:0 if c['nojoin'] else np] if S[i]['size'] <= t[1] and not hit(i, t)), None)
        if t: t[0].append(i); joined += 1
        else: total += make(i, np)
    if not c['ebp'] and joined and total >= 0x70:
        tab.clear(); np = 0; total = sum(make(i, 0) for i in V)
    return tab, np, total


def sort2(tab, lo, hi):
    """second sort: quicksort of Kernighan and Ritchie, pivot from the middle, only strictly greater keys pass"""
    key = lambda t: 1000 * t[2] // t[1]
    while lo < hi:
        m = lo + hi >> 1; tab[lo], tab[m] = tab[m], tab[lo]; last = lo; p = key(tab[lo])
        for i in range(lo + 1, hi + 1):
            if key(tab[i]) > p: last += 1; tab[last], tab[i] = tab[i], tab[last]
        tab[lo], tab[last] = tab[last], tab[lo]; sort2(tab, lo, last - 1); lo = last + 1


def simulate(c, L, uses, S):
    tab, np, total = assign(L, S, uses, c); raw = {i: k for k, t in enumerate(tab) for i in t[0]}
    if total > 0x80: sort2(tab, np, len(tab) - 1)
    return tab, np, total, raw


def offsets(tab, np, S=None):
    """symbol -> distance of its slot from the lowest local, with ebp as frame pointer from ebp (alignment of doubles left out)"""
    o = {}; p = 0
    for t in tab[np:]:
        n = t[1] + 3 & ~3; q = -p - n if EBP[0] else p
        for i in t[0]:
            o[i] = q
            for k, j in enumerate(S[i]['with'] if S and 'with' in S[i] else (), 1): o[j] = q + S[i]['size'] // (len(S[i]['with']) + 1) * k
        p += n
    return o


# ---- the original
def depths(ins):
    """depth of the stack before every instruction (0 = at the entry, negative below) when the types of the calls are not known: a call removes all its arguments
    unless an `add esp` behind it does; the first push of a callee-saved register saves it. {} when the ends do not meet"""
    first, last = {}, max((k for k, i in enumerate(ins) if i.mnemonic == 'ret'), default=0); cdecl = set()
    for i in ins:
        if i.mnemonic == 'push' and i.op_str in ('ebx', 'ebp', 'esi', 'edi'): first.setdefault(i.op_str, i.address)
    for _ in range(200):
        at, st, calls, again = {}, (0, 0), [], False                          # depth, depth without arguments
        for k, i in enumerate(ins):
            if i.address in at: st = at[i.address] if st is None or at[i.address][0] != st[0] else st
            if st is None: continue
            at[i.address] = st; d, b = st; m, o = i.mnemonic, i.op_str
            if m == 'push': d -= 4; b = d if first.get(o) == i.address or b > -12 and not calls and d > -13 and o not in first and b == d + 4 else b
            elif m == 'pop': d += 4; b = max(b, d)
            elif m in ('sub', 'add') and o.startswith('esp, ') and (n := o[5:])[0].isdigit():
                n = int(n, 0)
                if m == 'sub': d -= n; b = d if len(calls) == 0 and n > 12 or b == d + n and n > 12 else b
                elif b - d >= n: d += n
                elif (x := next((c for c in reversed(calls) if c not in cdecl), None)) is not None and n <= 0x60 and not any(j.mnemonic == 'ret' for j in ins[k:k + 8]): cdecl.add(x); again = True; break
                else: d += n; b = max(b, d)
            elif m == 'call':
                if d != b: calls.append(i.address)
                if i.address not in cdecl: d = b
            st = (d, b)
            if m[0] == 'j' and i.operands[0].type == 2: at.setdefault(i.operands[0].imm, st) if i.operands[0].imm > i.address else None
            if m == 'ret' and d: return {}
            if m in ('jmp', 'ret'): st = None
        if not again: return {a: s[0] for a, s in at.items()}
    return {}


def compare(c, res, module, rva):
    """target place of every variable: votes of the instructions that agree apart from their stack offsets; and every stack operand of the original"""
    import brief
    r, sm, A, B = res; f = brief.Flow(brief.World(module), rva); depth = {a - rva: s['esp'][1] for a, s in f.before.items() if s.get('esp', ('', None))[0] == 'S'}
    if not f.balanced and (g := depths(f.ins)): depth = {a - rva: v for a, v in g.items()}
    bp = c['ebp'] and [x[0] for x in A[:2]] == ['push ebp', 'mov ebp, esp']; R = 'ebp' if bp else 'esp'
    if bp: depth = {a - rva: 0 for a in f.idx}; f.balanced = True
    mask = lambda L: [re.sub(r'\[[^\]]*\b%s\b[^\]]*\]' % R, '[esp]', re.sub(r'(?<=^sub esp, ).*|(?<=^add esp, )0x.*', 'N', x[0])) for x in L]
    def raw(t):
        m = re.search(r'\[([^\]]*\b%s\b[^\]]*)\]' % R, t)
        return None if not m else sum(int(x.replace(' ', ''), 0) for x in re.findall(r'[+-] (?:0x[0-9a-f]+|\d+)$', m[1]))
    frame = lambda L: next((int(m[1], 0) for x in L if (m := re.match(r'sub esp, (0x\w+|\d+)$', x[0]))), 0)
    d = 0 if bp else frame(B) - frame(A); X, Y = mask(A), mask(B); pairs = []; at = lambda x: int(x[1].split()[0], 16)
    use = [(at(x), raw(x[0]) + depth[at(x)], x[0]) for x in A if raw(x[0]) is not None and at(x) in depth]
    for a, b, n in difflib.SequenceMatcher(None, X, Y, False).get_matching_blocks():
        for q in range(n):
            u, v = raw(A[a + q][0]), raw(B[b + q][0]); z = at(A[a + q])
            if u is not None and v is not None and z in depth: pairs.append((z, u + depth[z], v + depth[z] - d, A[a + q][0]))
    where = {s['i']: c['off'].get(s['p']) for s in c['syms']}; S = {s['i']: s for s in c['syms']}; ix = {s['p']: s['i'] for s in c['syms']}
    seq = [(ix[p], where[ix[p]] + o) for p, o, l, *_ in c['refs'] if p in ix and where[ix[p]] is not None]; cnt = collections.Counter(z for _, z in seq)
    shift = max(range(-64, 68, 4), key=lambda s: (sum((cnt & collections.Counter(p[2] + s for p in pairs)).values()), -abs(s)))
    vote = collections.defaultdict(collections.Counter); ours = [p[2] + shift for p in pairs]; slot = collections.defaultdict(list)
    kind = [k for p, _, _, k, _ in c['refs'] if p in ix and where[ix[p]] is not None]
    def sort(t):
        """address, load, store or both, as the compiler counts them"""
        m, x = t.split(' ', 1); w = '[' in x.split(', ')[0]
        return 'A' if m == 'lea' else 'S' if w and m in ('mov', 'fstp', 'fst', 'fistp', 'fist', 'movss', 'movaps', 'movups', 'movlps', 'movhps') or m[:3] == 'set' else 'LS' if w and m in ('add', 'sub', 'inc', 'dec', 'and', 'or', 'xor', 'shl', 'shr', 'sar', 'neg', 'not') else 'L'
    for (i, z), k in zip(seq, kind): slot[where[i]].append((i, (z - where[i], k)))
    for w, q in slot.items():                                                 # every slot for itself: its uses in the order of the code against the operands that lie in it
        size = max(S[i]['size'] for i, _ in q); u = [((z - w, k), p[1] + shift - (z - w)) for p, z in zip(pairs, ours) if w <= z < w + size for k in sort(p[3])]
        if len({i for i, _ in q}) == 1: vote[q[0][0]].update(x for _, x in u)
        elif len(u) == len(q): [vote[i].update([x]) for (i, _), (_, x) in zip(q, u)]
        else:
            for a, b, n in difflib.SequenceMatcher(None, [o for _, o in q], [o for o, _ in u], False).get_matching_blocks():
                for k in range(n): vote[q[a + k][0]][u[b + k][1]] += 1
    return {i: v for i, v in vote.items() if v}, where, d, f.balanced, [(a, u + shift, t) for a, u, t in use], frame(A), [(p[0], p[1] + shift, z, p[3]) for p, z in zip(pairs, ours)]


def original(use, frame, c, want, out):
    """slot table of the original from its stack operands; a dword without operand belongs to the object before it or to nothing"""
    n = collections.Counter(u & ~3 for _, u, _ in use if u < 0); S = {s['i']: s for s in c['syms']}; who = collections.defaultdict(list)
    for i, w in want.items(): who[w & ~3].append(f"{S[i]['name']}#{i}")
    lo = min([*n, *who], default=0); low = min(lo, -frame) if frame and -frame > lo - 0x1000 else lo; row = []; cover = set()
    for i, w in want.items(): cover |= {(w & ~3) + 4 * k for k in range((S[i]['size'] + 3) // 4)}
    out(f'stack of the original ({frame:#x} bytes below the saved registers), offset: operands, our variables there; <dead> = no operand and none of ours')
    p = low; line = []
    while p < 0:
        if p not in n and p not in cover:
            q = p
            while q < 0 and q not in n and q not in cover: q += 4
            line.append(f'  {p:#x}: <dead {q - p} bytes>'); p = q; continue
        if p in who or p in n and p not in cover: line.append(f'  {p:#x}: {n[p]} ' + ' '.join(who[p]) if p in who else f'  {p:#x}: {n[p]} not mapped')
        elif n[p]: line[-1] += f' +{n[p]}'
        p += 4
    out('\n'.join(line))


def score(o, want, weight):
    """uses in a wrong slot; the frame may be shifted as a whole"""
    z = [want[i] - o[i] for i in want if i in o]
    if not z: return 1 << 30
    k = collections.Counter(z).most_common(1)[0][0]; return sum(weight[i] for i in want if i in o and want[i] - o[i] != k)


def changes(L, uses, S):
    """one change of the list: (text, list, uses, symbols)"""
    loc = [i for i in L if S[i]['type'] != 5 and i < 1 << 20]; nm = lambda i: f"{S[i]['name']}#{i}"
    def put(L, i, uses, S):
        """every place in the list the variable may have with that count"""
        R = [x for x in L if x != i]; r = lambda x: (S[x]['size'], -uses[x]); a = sum(r(x) < r(i) for x in R); b = sum(r(x) <= r(i) for x in R)
        for k in range(a, b + 1): yield R[:k] + [i] + R[k:], f", list: behind {nm(R[k - 1])}" if k else ', list: first'
    for i in loc:
        for d in (0, -1, 1, -2, 2, -3, 3, 4, 5, 6):
            if uses[i] + d < 1: continue
            u = {**uses, i: uses[i] + d}
            for Q, t in put(L, i, u, S):
                if Q != L or d: yield (f"{nm(i)}: {uses[i]} -> {u[i]} uses" if d else f"{nm(i)}: last use elsewhere") + t, Q, u, S
    for i in loc: yield f'without {nm(i)}', [x for x in L if x != i], uses, S
    for i in loc: yield f'{nm(i)} overlaps everything', L, uses, {**S, i: {**S[i], 'hit': set(L)}}
    for i, j in itertools.combinations(loc, 2):
        if j not in S[i]['hit'] and i not in S[j]['hit']: yield f'{nm(i)} overlaps {nm(j)}', L, uses, {**S, i: {**S[i], 'hit': S[i]['hit'] | {j}}}
        elif S[i]['size'] == S[j]['size']: yield f'{nm(i)} does not overlap {nm(j)}', L, uses, {**S, i: {**S[i], 'hit': S[i]['hit'] - {j}}, j: {**S[j], 'hit': S[j]['hit'] - {i}}}
        if S[i]['size'] == S[j]['size'] and S[i]['size'] >= 4:                 # both in one array
            for a, b in ((i, j), (j, i)):
                T = {**S, a: {**S[a], 'size': 2 * S[a]['size'], 'hit': S[i]['hit'] | S[j]['hit'], 'with': (b,)}}; u = {**uses, a: uses[i] + uses[j]}
                for Q, t in put([x for x in L if x != b], a, u, T): yield f'array of {nm(a)}, {nm(b)}', Q, u, T
    e = 1 << 20; z = set(range(1 << 12)) | {e}
    if e in S: return
    for size in (1, 4, 8, 12, 16, 24, 28, 36, 48, 64):
        for n in (1, 2, 3, 4, 5, 6, 8):
            T = {**S, e: dict(i=e, type=4, name='NEW', size=size, hit=z)}; u = {**uses, e: n}
            for Q, t in put(L, e, u, T): yield f'one more variable of {size} bytes with {n} uses that overlaps everything', Q, u, T
    for i in loc:                                                             # two variables where we have one
        for n in range(1, uses[i]):
            T = {**S, e: {**S[i], 'i': e, 'name': 'SPLIT', 'hit': S[i]['hit'] - {i}}}; u = {**uses, e: n, i: uses[i] - n}
            for Q, t in put(L, i, u, T):
                for R, t in put(Q, e, u, T): yield f'{nm(i)}: two variables that do not overlap, {n} + {uses[i] - n} uses', R, u, T
    for i, j in itertools.combinations(loc, 2):                               # one variable where we have two
        if S[i]['size'] == S[j]['size'] and j not in S[i]['hit'] and i not in S[j]['hit']:
            T = {**S, i: {**S[i], 'hit': S[i]['hit'] | S[j]['hit']}}; u = {**uses, i: uses[i] + uses[j]}
            for Q, t in put([x for x in L if x != j], i, u, T): yield f'{nm(i)} and {nm(j)}: one variable', Q, u, T


def arrays(L, uses, S, goal):
    """neighbours in the original of equal size as one array of 2 to 6, up to three arrays at once: (text, list, uses, symbols)"""
    at = {}
    for i in goal:
        if S[i]['size'] >= 4 and (goal[i] not in at or uses[i] > uses[at[goal[i]]]): at[goal[i]] = i
    runs = []
    for q, i in at.items():
        r = [i]
        while len(r) < 6 and S[at.get(q + S[i]['size'] * len(r), i)]['size'] == S[i]['size'] and q + S[i]['size'] * len(r) in at:
            r.append(at[q + S[i]['size'] * len(r)]); runs.append(tuple(r))
    for n in (1, 2, 3):
        for c in itertools.combinations(runs, n):
            if len({x for r in c for x in r}) < sum(map(len, c)): continue
            Q = list(L); u = dict(uses); T = dict(S)
            for r in c:
                a = r[0]; T[a] = {**S[a], 'size': len(r) * S[a]['size'], 'hit': set().union(*(S[x]['hit'] for x in r)) - set(r), 'with': r[1:]}; u[a] = sum(uses[x] for x in r); Q = [x for x in Q if x not in r]
                k = lambda x: (T[x]['size'], -u[x]); Q.insert(next((n for n, x in enumerate(Q) if k(x) > k(a)), len(Q)), a)
            yield ' and '.join('array of ' + ', '.join(f"{S[x]['name']}#{x}" for x in r) for r in c), Q, u, T


def check(c):
    EBP[0] = bool(c['ebp'])
    S = {s['i']: s for s in c['syms']}; ix = {s['p']: s['i'] for s in c['syms']}; real = [s['i'] for s in c['syms']]; uses = {s['i']: s['uses'] for s in c['syms']}
    L, n = order(c['syms'], [ix[p] for p, *_ in c['refs'] if p in ix]); tab, np, total, raw = simulate(c, real, uses, S)
    return S, ix, real, uses, tab, np, total, raw, L == real and all(n[i] == uses[i] for i in S), [(set(t[0]), t[1], t[2]) for t in tab] == c['table']


def report(c, want=None, info=None, opt=(), out=print):
    S, ix, real, uses, tab, np, total, raw, a, b = check(c); last = {ix[p]: l for p, _, l, *_ in c['refs'] if p in ix}; low = offsets(tab, np)
    out(f"{c['name']}: {len(real)} variables, {len(tab) - np} slots, {total} bytes{', sorted twice' if total > 128 else ''}; simulation of the list {'agrees' if a else 'DIFFERS'}, of the slots {'agrees' if b else 'DIFFERS'}")
    goal = {i: v for i, v in (want or {}).items() if S[i]['type'] != 5 and i in low}; k0 = collections.Counter(goal[i] - low[i] for i in goal).most_common(1)[0][0] if goal else 0
    for k, t in enumerate(tab):
        if k < np and len(t[0]) == 1: continue
        for m in t[0]:
            s = S[m]; o = c['off'].get(s['p']); w = '' if want is None else '  want ?' if m not in want else f"  want {want[m]:#7x}" + (' <<<' if m in goal and goal[m] - low[m] != k0 else '')
            out(f"{k:3} (made {raw[m]:2}) off {'?' if o is None else hex(o):>7} size {t[1]:3} key {1000 * t[2] // t[1]:5} | list {real.index(m):3} {s['name'] + '#' + str(m):24} size {s['size']:3} uses {uses[m]:3} last use line {last.get(m, -1):4}{w}")
    if '--refs' in opt:
        x = ''; b = None; home = collections.defaultdict(set)
        for p, o, l, k, q in c['refs']:
            if p not in ix: continue
            if q != b: x += ' |'; b = q
            home[ix[p]].add(q); x += f" {S[ix[p]]['name']}#{ix[p]}{f'+{o}' if o else ''}:{l}{k}"
        out('uses in order (| = next basic block; :line, A address, L load, S store):' + x)
        z = lambda i: ' '.join(f"{S[j]['name']}#{j}" for j in S if j != i and (j in S[i]['hit'] or i in S[j]['hit']))
        for i in S: out(f"  {S[i]['name']}#{i} in {len(home[i])} blocks overlaps {z(i)}")
    if want is None: return
    b0 = score(low, goal, uses); out(f'uses in a wrong slot: {b0}')
    if not b0: return
    def value(L, u, T): t, np, _, _ = simulate(c, L, u, T); return score(offsets(t, np, T), goal, uses)
    R = []; seen = set(); lim = 400 if '--all' in opt else 40
    for text, Q, u, T in changes(real, uses, S):
        v = value(Q, u, T)
        if v < b0 and (text, v) not in seen: seen.add((text, v)); R.append((v, text, Q, u, T))
    out('order in the original: ' + ' '.join(f"{S[i]['name']}#{i}" for i in sorted(goal, key=lambda i: goal[i])))
    A = []
    for text, Q, u, T in arrays(real, uses, S, goal):
        v = value(Q, u, T)
        if v < b0: A.append((v, text.count(' and '), text))
    if A: out('vectors or scalars that are one array (wrong uses left; the last use of the array may move it in the list; look at the constructor calls before you believe it):')
    for v, _, text in sorted(A)[:lim // 2]: out(f'  {v:3}  {text}')
    R.sort(key=lambda x: x[0]); out('changes of the list that bring the order of the original nearer (wrong uses left, 0 = solved):')
    for x in R[:lim]: out(f'  {x[0]:3}  {x[1]}')
    if '--deep' in opt:
        D = []; done = set()
        for v, text, Q, u, T in R[:50]:
            for t2, Q2, u2, T2 in changes(Q, u, T):
                if 'one more' in t2 or 'two variables' in t2: continue
                w = value(Q2, u2, T2); k = tuple(sorted((text, t2)))
                if w < v and k not in done: done.add(k); D.append((w, text + '  +  ' + t2))
        D.sort(); out('pairs of changes:'); [out(f'  {w:3}  {t}') for w, t in D[:lim]]


def against(module, rva, file, name='', flags=()):
    """(attempt result, table of the function, comparison) of a draft; for scripts"""
    import search, attempt
    class Unit(search.Target):
        def isolate(s, *z): pass
    T = Unit(module, rva, file, name); q = T.title.split('::')
    res = attempt.measure(T.full(), module, rva, name.split('::')[-1] or (q[0] if len(q) == 1 else '@'.join(reversed(q)) if q[0] != q[-1] else '??0' + q[0]))
    if isinstance(res, str): return res, None, None
    n = res[0]['name'].split(' ')[0]; r = slots(T.text, T.flags + list(flags), tuple(Path(x) for x in T.include), n); c = r.get(n) or next(iter(r.values()), None)
    return res, c, c and not isinstance(res, str) and compare(c, res, module, rva)


def main(a):
    if not a or a[0] in ('-h', '--help'): print(__doc__); return 0
    force = {}
    while '--want' in a: k = a.index('--want'); x = a.pop(k + 1); a.pop(k); force[int(x.split('=')[0].split('#')[-1])] = int(x.split('=')[1], 0)
    f = a.pop(a.index('-f') + 1) if '-f' in a else ''; opt = {x for x in a if x[:2] == '--'}; a = [x for x in a if x != '-f' and x[:2] != '--']; R = cc.ROOT.resolve()
    if not Path(a[0]).suffix:
        res, c, z = against(a[0], int(a[1], 16), a[2], f, a[3:])
        if isinstance(res, str) or c is None: print(res if isinstance(res, str) else 'the function has no stack slots'); return 2
        print(f"{res[0]['name'][:100]}: {res[0]['ours']}/{res[0]['size']} bytes, {res[0]['diff']} differ, agree {res[0]['agree']:.3f}, {res[0]['masked']:.3f} without stack offsets")
        v, where, d, ok, use, frame, pairs = z; want = {i: x.most_common(1)[0][0] for i, x in v.items()}; want.update(force); S = {s['i']: s for s in c['syms']}
        print(f"frame of the original {-d:+} bytes against ours" + ('' if ok else '; stack depth of the original not proven') + ''.join(f"\n  {S[i]['name']}#{i} lies in several slots of the original: {({hex(k): n for k, n in x.items()})}" for i, x in v.items() if len(x) > 1))
        original(use, frame, c, {i: w for i, w in want.items() if S[i]['type'] != 5}, print); report(c, want, where, opt)
        if '--pairs' in opt: print('operands that lie elsewhere (original, ours):'); [print(f'  {a:05x} {u:#x} {v:#x}  {t}') for a, u, v, t in pairs if u - v != -d]
        return 0
    for x in a if '--verify' in opt else a[:1]:
        p = Path(x).resolve(); u = next((u for q in (R / 'config').glob('units*.json') for u in json.loads(q.read_text())['units'] if (R / u['src']).resolve() == p), None)
        flags = (match.PROFILES['exe'] if '--exe' in opt or u and u['module'] == 'prism3d' else ['-O2', '-G6', '-MD', '-W3'] + (u.get('flags', []) if u else ['-GX'])) + ([] if '--verify' in opt else a[1:])
        r = slots(p, flags, (cc.ROOT / 'src', cc.ROOT / 'src/include'), f)
        if '--verify' in opt:
            z = {n: check(c)[-2:] for n, c in r.items()}; g = sum(v == (True, True) for v in z.values()); print(f'{p.name}: list and slots simulated exactly for {g} of {len(z)} functions, {sum(check(c)[6] > 128 for c in r.values())} of them sorted twice', *[(n, v) for n, v in z.items() if v != (True, True)][:6])
        else: [report(c, opt=opt) for c in r.values()]
    return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
