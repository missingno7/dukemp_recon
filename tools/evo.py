"""Search over independent structural choices of one function (lane E7, P3); tools/search.py changes single spellings and does not leave a wrong structure, this does.

  python -I tools/evo.py MODULE RVA SPEC.txt [-f NAME] [--seconds 60] [--jobs 5] [--seed 1] [--top 12] [--unit src/x.cpp] [--flags "-YX"] [--from DIR]

SPEC is the function with its own static helpers (or a whole unit with its #includes; any file name); `// src/...cpp` in its first lines names the unit that gives the rest. The unit's functions of the same name and
number of parameters are left out. The text that all first alternatives give must compile. Marks, nested as you like, also around helpers and declarations:
  [[a||b||c]]          one choice; an alternative may be empty or have many lines. `||` inside ( ) or [ ] is the operator; with `|||` in a mark only that separates (needed if an alternative leaves a `(` open)
  [[name: a||b]]       marks with the same name choose together (same number of alternatives); a name also gives readable tables. `name:` = lower-case word in front of the first alternative
  [[order: L1 (newline) L2 ...]]   lines in any order; a line that starts with `+` stays behind the line above; a mark inside counts as one line; keep lines that need each other together (`+`)
Results: build/x/evo_<module>_<rva>/NN.cpp (text, key, score), unit.txt (whole unit with the best text), then for every mark the best score that each alternative reached ("needed" = the others are worse) and the share among the best
texts. Variants that do not compile are counted with the message and the alternative that never compiled; nothing is dropped silently. Score 0 = equal code; tools/lane.py check decides.
Spaces up to --all (default 4000) are compiled completely. --from DIR starts from the keys of an earlier run (same marks). A choice without influence must go back to the plain spelling.
"""
import argparse, collections, itertools, json, math, os, random, re, shutil, sys, time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
sys.path.insert(0, str(next(q for q in Path(__file__).resolve().parents if (q / 'tools/search.py').exists()) / 'tools'))
import search as S


class Mark:
    """one mark: gene name, alternatives (lists of text and marks), free order or not"""
    def __init__(s, gene, alts, order): s.gene, s.alts, s.order = gene, alts, order


def parse(t):
    """[text or Mark ...] and {gene: number of alternatives or ('order', n)}"""
    genes = {}; count = itertools.count(1)
    def body(i, inside):
        parts, seps, cur, start, depth, sq = [], [], [], i, 0, 0
        def flush(k):
            if k > start: cur.append(t[start:k])
        while i < len(t):
            if t.startswith('[[', i) and not len(re.compile(r'\[+').match(t, i)[0]) % 2:   # `in[[[a||b]]]`: the first of three is the operator
                flush(i); m, i = mark(i + 2, t.count('\n', 0, i) + 1); cur.append(m); start = i; continue
            if inside and not sq and t.startswith(']]', i): flush(i); parts.append(cur); return parts, seps, i + 2
            if t[i] == '(': depth += 1
            elif t[i] == ')': depth = max(0, depth - 1)
            elif t[i] == '[': sq += 1
            elif t[i] == ']': sq = max(0, sq - 1)
            elif inside and re.compile(r'\|{3}(?!\|)').match(t, i): flush(i); parts.append(cur); seps.append(3); cur = []; i += 3; start = i; depth = sq = 0; continue
            elif inside and not depth and not sq and t.startswith('||', i): flush(i); parts.append(cur); seps.append(2); cur = []; i += 2; start = i; continue
            i += 1
        if inside: raise S.Fail('a mark [[ is not closed')
        flush(i); return [cur], seps, i
    def mark(i, line):
        m = re.compile(r'\s*([a-z]\w*):(?!:)[ \t]?').match(t, i); name = m[1] if m and m[1] not in ('default', 'public', 'private', 'protected', 'done', 'failed') else ''
        parts, seps, j = body(m.end() if name else i, True)
        if 3 in seps:                                                   # only ||| separates: put the others together again
            new = [parts[0]]
            for p, q in zip(parts[1:], seps): new.append(p) if q == 3 else new.__setitem__(-1, new[-1] + ['||'] + p)
            parts = new
        if name == 'order':
            items = [[]]
            for x in parts[0] if len(parts) == 1 else [y for p in parts for y in [*p, '\n']]:
                if isinstance(x, Mark): items[-1].append(x); continue
                for k, l in enumerate(x.split('\n')):
                    if k:
                        if l.lstrip()[:1] == '+': l = l.replace('+', '', 1); items[-1].append('\n')
                        elif any(isinstance(z, Mark) or z.strip() for z in items[-1]): items.append([])
                        else: items[-1] = []
                    items[-1].append(l)
            items = [q for q in items if any(isinstance(z, Mark) or z.strip() for z in q)]
            g = f'order@{line}.{next(count)}'; genes[g] = 'order', len(items); return Mark(g, items, True), j
        g = name or f'line{line}.{next(count)}'
        if genes.setdefault(g, len(parts)) != len(parts): raise S.Fail(f'marks named {g} have different numbers of alternatives (line {line})')
        return Mark(g, parts, False), j
    return body(0, False)[0][0], genes


def render(tree, key, used=None):
    out = []
    for x in tree:
        if isinstance(x, str): out.append(x); continue
        v = key[x.gene]
        if used is not None: used[x.gene] = v
        out.append('\n'.join(render(x.alts[i], key, used) for i in v) if x.order else render(x.alts[v], key, used))
    return ''.join(out)


def everything(tree): return ''.join(x if isinstance(x, str) else '\n'.join(everything(a) for a in x.alts) for x in tree)
def params(h): m = re.search(r'\(([^()]*(?:\([^()]*\)[^()]*)*)\)\s*(const)?[^()]*$', S.mask(h)); q = m[1].strip() if m else ''; return 0 if q in ('', 'void') else q.count(',') + 1


class Whole(S.Target):
    """target whose changing part is all text of the spec, helpers included; every variant is a file of its own"""
    def __init__(s, module, rva, file, name, top, text, part, words): s.part, s.words = part, words; super().__init__(module, rva, file, name, top, text=text)
    def host(s):
        super().host(); a = s.text.find(s.part)
        if a < 0: raise S.Fail('the text of the spec is not in the unit')
        s.static = bool(re.match(r'\s*(static|inline|__inline)\b', s.text[s.cands[0][0]:s.cands[0][1]])); s.cands = [(a, a + len(s.part))]
    def layout(s, how):
        keep = s.start; s.start = '//\n' + s.words; p = super().layout(how); s.start = keep
        if p and s.static: C = S.context(str(p)); C['after'] += f'\nvoid *search_keep = (void *){s.title};\n'; Path(p).write_bytes(S.pickle.dumps(C)); S.context.cache_clear()
        return p
    def packed(s, C): return None


def unit(module, rva, spec, tree, default, a):
    """(path, whole text) of the unit with the default text in it"""
    if S.INC.search(default): return spec, default
    base = next((q for q in spec.parents if (q / 'config').is_dir() and (q / 'src').is_dir()), S.ROOT); m = re.search(r'\bsrc/[\w/.]+\.cpp\b', a.unit or '\n'.join(default.split('\n')[:8]))
    if not m or not (base / m[0]).exists(): raise S.Fail('name the unit (src/...cpp) in the first lines or with --unit')
    u = (base / m[0]).read_text(encoding='latin1').replace('\r\n', '\n'); mine = set()
    for t in [default, everything(tree)]:
        for q in S.items(t):
            if q[0]: mine.add((S.title(q[3]), params(q[3])))
    at = None; where = {}
    for n, r in S.addresses(module).items(): where.setdefault(S.plain(n) if n[:1] in '?_' else n, r)
    d = [q for q in S.items(u) if q[0]]; gone = [q for q in d if (S.title(q[3]), params(q[3])) in mine]; own = [q for q in gone if where.get(S.title(q[3])) == rva]
    if own: at = own[0][1]
    else:
        before = [(where[S.title(q[3])], q[2]) for q in d if q not in gone and where.get(S.title(q[3]), rva) < rva]; at = max(before)[1] if before else 0   # behind its neighbour in the original
        if not before: later = [q for q in d if q not in gone and where.get(S.title(q[3]), 0) > rva]; at = later[0][1] if later else len(u)
    for q in reversed(gone): u = u[:q[1]] + u[q[2]:]; at -= q[2] - q[1] if q[1] < at else 0
    return base / m[0], u[:at] + '\n' + default + '\n' + u[at:]


def chances(genes): return math.prod(math.factorial(n[1]) if isinstance(n, tuple) else n for n in genes.values())
def fresh(n, rng): return tuple(rng.sample(range(n[1]), n[1])) if isinstance(n, tuple) else rng.randrange(n)
def near(v, n, rng):
    if not isinstance(n, tuple): return fresh(n, rng)
    q = list(v)
    if len(q) > 1: q.insert(rng.randrange(len(q)), q.pop(rng.randrange(len(q))))
    return tuple(q)
def values(v, n):
    """all neighbours of one gene"""
    if not isinstance(n, tuple): return [i for i in range(n) if i != v]
    out = set()
    for i in range(len(v)):
        for j in range(len(v)): q = list(v); q.insert(j, q.pop(i)); out.add(tuple(q))
    return sorted(out - {v})


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument('module'); p.add_argument('rva'); p.add_argument('spec'); p.add_argument('-f', default='')
    p.add_argument('--seconds', type=float, default=60); p.add_argument('--jobs', type=int, default=5); p.add_argument('--seed', type=int, default=1); p.add_argument('--top', type=int, default=12); p.add_argument('--unit', default=''); p.add_argument('--flags', default=''); p.add_argument('--from', dest='old', default=''); p.add_argument('--all', type=int, default=4000)
    a = p.parse_args(); a.jobs = min(a.jobs, 5); rva = int(a.rva, 16); spec = Path(a.spec).resolve(); rng = random.Random(a.seed); top = S.scratch(); os.environ['SEARCH_FILES'] = '1'
    try:
        tree, genes = parse(spec.read_text(encoding='latin1').replace('\r\n', '\n')); first = {g: tuple(range(n[1])) if isinstance(n, tuple) else 0 for g, n in genes.items()}; default = render(tree, first)
        path, text = unit(a.module, rva, spec, tree, default, a); known = {r: n for n, r in S.addresses(a.module).items()}.get(rva, ''); name = a.f or known or [S.title(q[3]) for q in S.items(default) if q[0]][-1]; part = default
        if path == spec:                                              # a whole unit: only the part behind the includes changes
            cut = max([q.end() for q in re.finditer(r'(?m)^[ \t]*#[ \t]*include[^\n]*\n', S.mask(default, False)) if q.end() <= min([d[1] for d in S.items(default) if d[0]] or [0])] or [0])
            if not isinstance(tree[0], str) or S.INC.search(default[cut:]) or not tree[0].startswith(default[:cut]): raise S.Fail('marks must stand behind the #include lines')
            tree = [tree[0][cut:], *tree[1:]]; part = default[cut:]
        if a.flags: old = S.match.PROFILES; S.match.PROFILES = {k: [*v, *a.flags.split()] for k, v in old.items()}
        with ProcessPoolExecutor(a.jobs, initializer=S.calm) as ex: search(a, rva, spec, tree, genes, first, Whole(a.module, rva, path if path.suffix.lower() in ('.cpp', '.c', '.cxx') else path.with_name(path.name + '.cpp'), name, top, text, part, everything(tree)), ex, rng)
    except S.Fail as e: print('ERROR', e); return 2
    finally: shutil.rmtree(top, ignore_errors=True)
    return 0


def search(a, rva, spec, tree, genes, first, T, ex, rng):
    Q = S.Search.__new__(S.Search); Q.T, Q.ex, Q.n = T, ex, 0          # only many() of it is used
    t0 = time.time(); seen, good, lost, tries = {}, [], [], 0; total = chances(genes); tried = collections.Counter(); fail = collections.Counter(); pool = [first]; codes = set(); quiet = 0; around = set()
    def ident(k): return tuple(sorted(k.items()))
    def add(k, B):
        u = {}; x = render(tree, k, u)
        if x in seen: return False
        seen[x] = 1; B[x] = (k, u); return True
    B = {}; add(first, B)
    if a.old:
        for f in sorted(Path(a.old).glob('*.cpp')):
            m = re.search(r'(?m)^// key (\{.*\})$', f.read_text(encoding='latin1')); k = json.loads(m[1]) if m else {}; k = {g: tuple(v) if isinstance(v, list) else v for g, v in k.items() if g in genes and isinstance(v, list) == isinstance(genes[g], tuple)}
            if k: add({**first, **k}, B)
    full = itertools.product(*(list(itertools.permutations(range(n[1]))) if isinstance(n, tuple) else range(n) for n in genes.values())) if total <= a.all else None
    while time.time() - t0 < a.seconds:
        size = 300 if tries else 60; spin = 0
        if full is not None:
            for v in full:
                add(dict(zip(genes, v)), B)
                if len(B) >= 300: break
        else:
            for sc, _, _, k, _, x in good[:3]:                        # every single change of the best ones, so that the end is a true local optimum
                if x in around or len(B) > size: continue
                around.add(x)
                for g, n in genes.items():
                    for v in values(k[g], n): add({**k, g: v}, B)
            while len(B) < size and spin < 20000:
                spin += 1; k = {g: fresh(n, rng) for g, n in genes.items()}
                if good and rng.random() < .9:
                    b = rng.choice(pool[:60]); r = rng.random()
                    if r < .45:
                        o = rng.choice(pool); q = rng.choice((.05, .1, .2, .4)); k = {g: o[g] if rng.random() < q else b[g] for g in genes}
                    else: k = dict(b)
                    for g in rng.sample(list(genes), min(len(genes), rng.choice((1, 1, 2, 2, 3, 4)))): k[g] = near(k[g], genes[g], rng)
                add(k, B)
        if not B: break
        for x, r in Q.many(list(B)).items():
            k, u = B[x]; tries += 1
            for g, v in u.items(): tried[g, v] += 1; fail[g, v] += not r
            if r: good.append((r['score'], r['diff'], len(x), k, u, x)); codes.add(r['key'])
            else: lost.append(x)
        B = {}; good.sort(key=lambda q: q[:3]); pool = []; c = collections.Counter()
        for q in good:
            c[q[0]] += 1
            if c[q[0]] <= 25: pool.append(q[3])
            if len(pool) >= 200: break
        if good and not good[0][0]: quiet += 1
        if quiet > 1 and full is None: break                        # equal: one more round shows which choices the bytes need
    out = Path(os.environ.get('EVO_OUT') or spec.parent / f'evo_{a.module}_{rva:x}'); out.mkdir(parents=True, exist_ok=True)
    for f in out.glob('*.cpp'): f.unlink()
    print(f"{a.module} {rva:#x} {T.title}: {len(genes)} marks, {total:.3g} combinations, {tries} compiled{' (all)' if full is not None and time.time() - t0 < a.seconds else ''} in {time.time() - t0:.0f} s, {len(codes)} different results, unit: {T.how}{'; ' + T.note if T.note else ''}")
    print('start', S.line(T.real))
    if lost:
        why = collections.Counter(); sample = rng.sample(lost, min(48, len(lost)))
        for o, log in S.compile_many(S.context(T.ctx), sample): e = re.search(r'(?m)(?:fatal )?error (C\d+: .*)|^.*(INTERNAL.*)$', log); why[(e[1] or e[2])[:150] if e else f'compiled, but without {T.name}' if o else 'no message'] += 1
        print(f'LOST {len(lost)} of {tries} variants gave no result; reasons in a sample of {len(sample)}:'); [print(f'  {n} x {w}') for w, n in why.most_common(5)]
        dead = [f'{g}={v}' for (g, v), n in sorted(tried.items(), key=str) if not isinstance(v, tuple) and n >= 3 and fail[g, v] == n]; dead and print('  never compiled: ' + ', '.join(dead))
    if not good: return
    done = {}; rows = [q for q in good if q[0] not in done and not done.update({q[0]: 1})][:a.top]
    rows += [q for q in good if q not in rows][:max(0, a.top - len(rows))]; rows.sort(key=lambda q: q[:3])
    for i, (sc, df, _, k, u, x) in enumerate(rows, 1): (out / f'{i:02}.cpp').write_text(f'// score {sc}, {df} bytes differ\n// key {json.dumps(k)}\n{x}', encoding='latin1')
    print('best: ' + ', '.join(f'{i:02} {q[0]}/{q[1]}' for i, q in enumerate(rows, 1)) + f' (score/bytes) in {out}')
    (out / 'unit.txt').write_text(T.text[:T.a] + good[0][5] + T.text[T.b:], encoding='latin1')
    r = T.confirm(good[0][5]); print('first in the ordinary build:', S.line(r) + ('  EQUAL' if r['equal'] else '') if r else 'does not compile')
    if r and not r['diff'] and not r['equal']: print('TARGET: ' + '; '.join(S.targets(T.full(T.text[:T.a] + good[0][5] + T.text[T.b:]), T.name, a.module, rva)))
    m = good[0][0]; ties = [q for q in good if q[0] <= m + 1e-9]; share = ties if len(ties) >= 20 else good[:20]; short = lambda v: re.sub(r'\s+', ' ', v).strip()[:46] or '(empty)'; marks = {}
    def find(t):
        for x in t:
            if isinstance(x, Mark): marks.setdefault(x.gene, x); [find(z) for z in x.alts]
    find(tree); print(f'choices (best score with it; share of the {len(share)} best texts, {len(ties)} reach the best score):')
    for g, n in genes.items():
        c = collections.Counter(q[4].get(g) for q in share)
        if isinstance(n, tuple):
            pairs = [f'{i + 1}<{j + 1}' for i in range(n[1]) for j in range(n[1]) if i != j and all(q[4][g].index(i) < q[4][g].index(j) for q in ties if g in q[4])]; print(f"  {g}: best {' '.join(str(i + 1) for i in good[0][3][g])}; true in all best texts: {' '.join(pairs[:20]) or 'nothing'}"); continue
        b = {v: min((q[0] for q in good if q[4].get(g) == v), default=None) for v in range(n)}; ok = [v for v in b if b[v] is not None and b[v] <= m + 1e-9]; mode = 'free' if len(ok) == n else 'needed' if len(ok) == 1 else 'unused in the best' if not ok else ''
        print(f'  {g} {mode}: ' + ' | '.join(f"{v}{'*' if good[0][4].get(g) == v else ''} {b[v] if b[v] is not None else 'no result'} ({100 * c[v] // len(share)}%) {short(everything(marks[g].alts[v]))}" for v in range(n)))


if __name__ == '__main__': sys.exit(main())
