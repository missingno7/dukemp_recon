"""Mixed access: one local for some of the uses of an expression, the full expression for the others (docs/idioms.md; solved 0x49650, 0x94c50, 0xda40, granny 0x36fa0).

  python -I tools/mixed.py MODULE RVA FILE "vec3_t *dir = route_dir" ["cspass_t *cp = &shader->pass[p]" ...] [--uses 6] [--jobs 3] [--lines A-B] [--keep DIR]

For each declaration: it is put in front of every line (inside --lines, counted in FILE) after which the expression is used, and every subset of the next --uses uses in the same block is replaced.
A declaration `T *p = &E` replaces `E.` by `p->` and `E` by `(*p)`; `T &r = E` and `T *p = E` replace E by the name. Prints the variants that differ least. Candidates only: tools/match.py decides."""
import sys, re, argparse, itertools, tempfile, subprocess
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
ROOT = Path(__file__).resolve().parents[1]


def variants(text, decl, uses, lo, hi):
    m = re.match(r'\s*(.*?)(\w+)\s*=\s*(&?)(.+?);?\s*$', decl); name, amp, e = m[2], m[3], m[4]
    pat = re.compile((r'(?<![\w.>])' if re.match(r'\w', e) else '') + re.escape(e) + (r'(?!\w)' if re.search(r'\w$', e) else '')); L = text.split('\n')
    for n in range(lo, hi):
        if not L[n].strip() or re.match(r'\s*(\}|else\b|case\b|default\b|\{)', L[n]) or n and re.search(r'(?:\)|else|\|\||&&|,)\s*$', L[n - 1]): continue
        ind = re.match(r'\s*', L[n])[0]; found = []; d = 0
        for k in range(n, hi):
            d += L[k].count('{') - L[k].count('}')
            if d < 0: break
            found += [(k, x.start(), x.end()) for x in pat.finditer(L[k])]
        found = found[:uses]
        if not found or found[0][0] > n + 1: continue
        for c in range(1, len(found) + 1):
            for sub in itertools.combinations(found, c):
                M = L[:]
                for k, a, b in reversed(sub):
                    tail = M[k][b:]
                    M[k] = M[k][:a] + (name + '->' + tail[1:] if amp and tail[:1] == '.' else ('(*%s)' % name if amp else name) + tail)
                yield f'{decl} | line {n + 1} | uses ' + ' '.join(f'{k + 1}:{a}' for k, a, b in sub), '\n'.join(M[:n] + [ind + decl.rstrip(';') + ';'] + M[n:])


def main():
    p = argparse.ArgumentParser(); p.add_argument('module'); p.add_argument('rva'); p.add_argument('file'); p.add_argument('decl', nargs='+'); p.add_argument('--uses', type=int, default=6)
    p.add_argument('--jobs', type=int, default=3); p.add_argument('--lines'); p.add_argument("--keep"); p.add_argument("--show", type=int, default=12); a = p.parse_args()
    text = Path(a.file).read_text(encoding='latin1').replace('\r\n', '\n'); N = text.count('\n') + 1; lo, hi = (int(x) for x in a.lines.split('-')) if a.lines else (1, N)
    V = {}
    for d in a.decl:
        for n, t in variants(text, d, a.uses, lo - 1, min(hi, N)): V.setdefault(t, n)
    V = [(n, t) for t, n in V.items()]
    with tempfile.TemporaryDirectory() as tmp:
        for i, (n, t) in enumerate(V): (Path(tmp) / f'{i:05}.cpp').write_text(t, encoding='latin1', newline='\n')
        files = sorted(Path(tmp).glob('*.cpp')); parts = [files[i:i + 12] for i in range(0, len(files), 12)]
        run = lambda q: subprocess.run([sys.executable, '-I', str(ROOT / 'tools/attempt.py'), a.module, a.rva, *map(str, q)], cwd=ROOT, capture_output=True, text=True, errors='replace').stdout if len(q) > 1 else ''
        if len(parts) > 1 and len(parts[-1]) == 1: parts[-2] += parts.pop()  # one file alone gets another output
        with ThreadPoolExecutor(a.jobs) as ex: out = '\n'.join(ex.map(run, parts))
    R = sorted((int(m[3]), int(m[2]) != int(m[1]) and 1 or 0, int(m[0])) for m in re.findall(r'^(\d{5})\.cpp: size (\d+)/(\d+), (\d+) bytes differ', out, re.M))
    print(f'{len(V)} variants, {len(R)} compiled')
    for diff, _, i in R[:a.show]: print(f'{diff:5} bytes  {V[i][0]}')
    if a.keep and R:
        Path(a.keep).mkdir(parents=True, exist_ok=True)
        for diff, _, i in R[:3]: (Path(a.keep) / f'{diff}_{i}.cpp').write_text(V[i][1], encoding='latin1', newline='\n')


if __name__ == '__main__': main()
