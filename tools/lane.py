"""Private copies of the project for parallel work. A lane edits only its own tree; what it submits is merged with the main tree and must pass the gate first.

  in the main tree:  python -I tools/lane.py new NAME          make build/lanes/NAME (own src, config, tools, db and copies of the reference binaries)
                     python -I tools/lane.py commit "MESSAGE"  commit src, config, docs, tools of the main tree while no lane is submitting (integrator only)
  in a lane tree:    python -I tools/lane.py check             all units, all functions: what is new, what would be lost, what does not match in the files you changed
                     python -I tools/lane.py sync              merge the newer main tree into this lane
                     python -I tools/lane.py submit "NOTE"     sync, check, then copy the changes to the main tree. Refused if an accepted function is lost or if a file would be deleted that NOTE does not name

check uses objects cached by content (source, every included file, flags, toolchain lock). It is not the final proof: tools/publish.py compiles everything fresh.
Merging is three-way: text files with git merge-file, config/*.json by entry. In a conflict text gets markers (docs/idioms.md keeps the rows of both sides) and a JSON entry keeps the value of the main tree.
"""
import datetime, hashlib, json, msvcrt, os, re, shutil, subprocess, sys, time, uuid
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
ROOT = Path(__file__).resolve().parent.parent
MARK = ROOT / '.lane'
MAIN = Path(json.loads(MARK.read_text())['main']) if MARK.exists() else ROOT
LANES, BASE = MAIN / 'build/lanes', ROOT / '.base'
FIXED = {'config/' + x for x in ('assembly.json', 'builds.json', 'heldout.json', 'oracles.json', 'toolchain.json', 'units_simd.json', 'symbols_simd.json')}
BINARIES = ['assets/gog', 'assets/duke', 'research/ref/patch']
EXTRA = ['research/ref/cd_editor/p3builder.exe']


class Lock:
    """One writer of the main tree. The system releases the lock when the process ends."""
    def __enter__(s):
        LANES.mkdir(parents=True, exist_ok=True); s.f = open(LANES / 'lock', 'a+'); t = time.time()
        while True:
            try: s.f.seek(0); msvcrt.locking(s.f.fileno(), msvcrt.LK_NBLCK, 1); return s
            except OSError:
                if time.time() - t > 540: raise SystemExit('the main tree is busy for 9 minutes; try again')
                time.sleep(0.5)
    def __exit__(s, *a): s.f.seek(0); msvcrt.locking(s.f.fileno(), msvcrt.LK_UNLCK, 1); s.f.close()


MERGED_DOCS = ('docs/idioms.md', 'docs/linking.md')         # lanes write these; other documents only the lead


def files(top, part):
    """merged part: src, config, MERGED_DOCS. copied part: the rest of docs, tools, db"""
    out = {}
    for d in ('src', 'config', 'docs') if part == 'merged' else ('docs', 'tools', 'db'):
        for p in (top / d).rglob('*'):
            r = p.relative_to(top).as_posix()
            if p.is_file() and '__pycache__' not in r and (r.startswith('docs/') and r not in MERGED_DOCS) == (part == 'copied' and d == 'docs'): out[r] = p
    return out


def patient(f, *a):
    """other programs (virus scanner, indexer) hold a fresh file for a moment"""
    for i in range(25):
        try: return f(*a)
        except PermissionError: time.sleep(0.2)
    return f(*a)


def text(p): return patient(p.read_bytes).replace(b'\r\n', b'\n') if p and p.exists() else None


def put(p, b):
    p.parent.mkdir(parents=True, exist_ok=True); t = p.with_name(f'{p.name}.{os.getpid()}.new'); patient(t.write_bytes, b); patient(os.replace, t, p)


def refresh():
    """tools, db and docs of the main tree replace those of the lane"""
    a, b = files(MAIN, 'copied'), files(ROOT, 'copied')
    for r, p in a.items():
        q = b.get(r)
        if not q or q.stat().st_size != p.stat().st_size or q.stat().st_mtime_ns != p.stat().st_mtime_ns: (ROOT / r).parent.mkdir(parents=True, exist_ok=True); patient(shutil.copy2, p, ROOT / r)


# ---- config files: entries instead of lines

def flat(b):
    """entries of a config file: {key tuple: value}"""
    if b is None: return {}
    d = json.loads(b)
    if isinstance(d, dict) and set(d) == {'units'}: return {('unit', u['module'], u['src']): u for u in d['units']}
    if isinstance(d, list): return {('item', x['at'], x['old']): x for x in d}
    if all(isinstance(v, dict) and all(isinstance(w, dict) for w in v.values()) for v in d.values()): return {('name', k, n): v for k, x in d.items() for n, v in x.items()}
    return {('key', k): v for k, v in d.items()}


def write(e, like):
    j = json.dumps; kind = next(iter(e))[0] if e else 'key'
    if kind == 'unit': s = '{"units": [\n' + ',\n'.join(j(v) for v in e.values()) + '\n]}\n'
    elif kind == 'item': s = '[\n' + ',\n'.join(j(v) for v in e.values()) + '\n]\n'
    elif kind == 'name':
        m = {}
        for (_, k, n), v in sorted(e.items()): m.setdefault(k, []).append(f'{j(n)}: {j(v)}')
        s = '{\n' + ',\n'.join(f'{j(k)}: {{\n' + ',\n'.join(v) + '\n}' for k, v in m.items()) + '\n}\n'
    else: s = '{\n' + ',\n'.join(f'{j(k[1])}: {j(v)}' for k, v in sorted(e.items())) + '\n}\n'
    return s.encode()


def merge_json(r, base, mine, main, bad):
    b, x, y = flat(base), flat(mine), flat(main); out = {}
    for k in [*y, *(k for k in x if k not in y)]:
        p, q, o = x.get(k), y.get(k), b.get(k)
        if p == q or p == o: v = q
        elif q == o: v = p
        else: v = q; bad.append(f'{r}: {k[-1]}: main tree has {json.dumps(q)}, yours {json.dumps(p)} was dropped')
        if v is not None: out[k] = v
    return write(out, main) if out else main


def merge_text(r, base, mine, main, bad):
    d = ROOT / 'build/tmp'; d.mkdir(parents=True, exist_ok=True); fs = [d / f'merge_{os.getpid()}_{i}' for i in range(3)]
    for f, b in zip(fs, (mine, base or b'', main)): f.write_bytes(b)
    p = subprocess.run(['git', 'merge-file', '-p', *(['--union'] if r == 'docs/idioms.md' else []), '-L', 'yours', '-L', 'base', '-L', 'main tree', *map(str, fs)], capture_output=True)
    for f in fs: f.unlink()
    if p.returncode: bad.append(f'{r}: conflict markers left in your file')
    return p.stdout


def sync():
    """merge the main tree into the lane; list of conflicts"""
    refresh(); B, X, Y = files(BASE, 'merged'), files(ROOT, 'merged'), files(MAIN, 'merged'); bad = []
    for r in sorted({*B, *X, *Y}):
        b, x, y = text(B.get(r)), text(X.get(r)), text(Y.get(r))
        if x == y or y == b: v = x
        elif x == b or r in FIXED: v = y
        elif b is None and r in MERGED_DOCS: put(ROOT / 'build/x' / (Path(r).name + '.mine'), x or b''); v = y; print(f'{r}: merged from now on; your former copy: build/x/{Path(r).name}.mine')
        elif r == 'config/accepted.json': v = y
        elif x is None or y is None: bad.append(f'{r}: removed on one side and changed on the other; kept'); v = x if y is None else y
        elif r.endswith('.json'): v = merge_json(r, b, x, y, bad)
        else: v = merge_text(r, b, x, y, bad)
        if v is None: patient((ROOT / r).unlink, True)
        elif v != x: put(ROOT / r, v)
        if y is None: patient((BASE / r).unlink, True)
        elif y != b: put(BASE / r, y)
    return bad


def changed():
    B, X = files(BASE, 'merged'), files(ROOT, 'merged'); return [r for r in sorted({*B, *X}) if text(B.get(r)) != text(X.get(r))]


# ---- check

INC = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*["<]([^">]+)[">]', re.M)


def scratch(ch):
    """new C++ files and headers that no unit compiles and no source includes"""
    new = [r for r in ch if re.fullmatch(r'src/.*\.(cpp|c|h)', r) and (ROOT / r).exists() and not (MAIN / r).exists()]
    if not new: return []
    used = {u['src'] for p in (ROOT / 'config').glob('units*.json') for u in json.loads(p.read_text())['units']}
    inc = {m for p in (ROOT / 'src').rglob('*') if p.suffix in ('.h', '.c', '.cpp') for m in re.findall(r'#\s*include\s*[<"][^>"\n]*?([\w.]+)[>"]', p.read_text(encoding='latin1'))}
    return [r for r in new if r not in used and Path(r).name not in inc]


def closure(top, read, direct):
    """the source and every project file it can include (all candidates of every search directory)"""
    seen, todo = {top}, [top]
    while todo:
        f = todo.pop()
        if f not in direct:
            c = {os.path.normpath(d / n.decode('latin1')) for n in INC.findall(read(f)) for d in (os.path.dirname(f), ROOT / 'src', ROOT / 'src/include') for d in (Path(d),)}
            direct[f] = [x for x in c if os.path.isfile(x)]
        for x in direct[f]:
            if x not in seen: seen.add(x); todo.append(x)
    return seen


def cached_build(units, fresh=()):
    """fresh: sources to compile again although the cache has them"""
    import cc, match; from coff import Obj; C, D, H = {}, {}, {}; top = str(ROOT.resolve()); store = LANES / '_cache'; store.mkdir(parents=True, exist_ok=True); pin = text(ROOT / 'config/toolchain.json') + text(ROOT / 'tools/cc.py')
    def read(p):
        if p not in C: b = Path(p).read_bytes(); H[p] = os.path.relpath(p, top).encode() + b'\0' + hashlib.sha256(b).digest(); C[p] = b   # C last: other threads test it
        return C[p]
    def one(u):
        s = (ROOT / u['src']).resolve(); fl = match.PROFILES[u.get('profile', 'dll')] + u.get('flags', []); h = hashlib.sha256(pin + repr(fl).encode() + u['src'].encode())
        for p in sorted(closure(str(s), read, D)): read(p); h.update(H[p])
        f = store / h.hexdigest()
        if f.exists() and u['src'] not in fresh:
            try: os.utime(f)
            except OSError: pass
            return Obj(f.read_bytes())
        try: o = cc.build(s, fl)
        except cc.CompileError as e: raise SystemExit(f"{u['src']}: {str(e)[-1500:]}")
        t = store / f'{uuid.uuid4().hex}.tmp'; t.write_bytes(o)
        try: t.replace(f)
        except OSError: t.unlink(missing_ok=True)              # another lane just wrote the same object
        return Obj(o)
    with ThreadPoolExecutor(6) as ex: return list(ex.map(one, units))


def check(accept=False):
    """same judgement as tools/verify.py without its self tests; (passed, new functions, bytes)"""
    import verify; from match import extents
    old = json.loads(verify.ACC.read_text()); ch = set(changed()); units, asm, fns = verify.run(cached_build)
    def strict(): return {f'{f.module}:{f.rva:#x}' for f in fns if f.state == 'STRICT'}
    if lost := {old[k]['unit'] for k in set(old) - strict()} & {u['src'] for u in units}:        # the compiler now and then gives another result for the same source (docs/idioms.md)
        print('compiled again:', *sorted(lost)); units, asm, fns = verify.run(lambda us: cached_build(us, lost))
    ok, have = verify.judge(units, asm, fns, ['--accept'] if accept else []); new = sorted(k for k in have if k not in old)
    size = lambda k: extents(k.split(':')[0], True).get(int(k.split(':')[1], 16), len(have[k].data))
    touched = {u['src'] for u in units if u['src'] in ch}; print(f'new {len(new)} functions, {sum(map(size, new))} bytes')
    for f in fns:
        if f.unit in touched and f.state in ('MISMATCH', 'RELOC_NORMALIZED', 'UNPLACED') and not (f.state == 'UNPLACED' and f.name.startswith(('??_', '_$E', '$'))): print(f'  {f.state} {f.unit.split("/")[-1]} {f.rva or 0:#x} {f.name[:90]} | {f.why[:260]}')
    return ok, new, sum(map(size, new))


def main(a):
    c = a[0] if a else ''
    if c == 'new' and MAIN == ROOT:
        d = LANES / a[1]
        if d.exists(): raise SystemExit(f'{d} exists')
        from pelib import PATHS
        with Lock():
            for x in ('src', 'config', 'docs', 'tools', 'db'): shutil.copytree(ROOT / x, d / x, ignore=shutil.ignore_patterns('__pycache__'))
            for x in ('src', 'config'): shutil.copytree(ROOT / x, d / '.base' / x)
            for x in MERGED_DOCS: put(d / '.base' / x, (ROOT / x).read_bytes())
            shutil.copyfile(ROOT / 'AGENTS.md', d / 'AGENTS.md')
        for f in [f'{b}/{p}' for b in BINARIES for p in PATHS.values()] + EXTRA:
            if (ROOT / f).exists(): (d / f).parent.mkdir(parents=True, exist_ok=True); shutil.copyfile(ROOT / f, d / f)
        (d / 'near').mkdir(); (d / '.lane').write_text(json.dumps({'main': str(ROOT), 'name': a[1]})); print(d); return 0
    if c == 'commit' and MAIN == ROOT:
        with Lock():
            subprocess.run([sys.executable, '-I', 'tools/readme.py'], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            subprocess.run(['git', 'add', 'src', 'config', 'docs', 'tools', 'README.md'], cwd=ROOT, check=True, capture_output=True)
            return subprocess.run(['git', 'commit', '-qm', a[1] + '\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>'], cwd=ROOT).returncode
    if not MARK.exists() or c not in ('check', 'sync', 'submit'): raise SystemExit(__doc__)
    if c == 'check': return 0 if check()[0] else 1
    with Lock():
        bad = sync(); print(*bad, sep='\n', end='\n' if bad else '')
        if c == 'sync' or bad: print('synchronized' if not bad else 'NOT SUBMITTED: look at the conflicts, then try again' if c == 'submit' else 'conflicts'); return int(bool(bad))
        ch = changed(); fixed = [r for r in ch if r in FIXED]
        if fixed: raise SystemExit(f'NOT SUBMITTED: report changes to {fixed}, a lane does not make them')
        dev = [r for r in ch if re.fullmatch(r'(con|prn|aux|nul|com\d|lpt\d)', Path(r).name.split('.')[0], re.I)]
        if dev: raise SystemExit(f'NOT SUBMITTED: {dev}: reserved device name of Windows, Git cannot open such a file')
        marks = [r for r in ch if (ROOT / r).exists() and b'<<<<<<< yours' in (ROOT / r).read_bytes()]
        if marks: raise SystemExit(f'NOT SUBMITTED: conflict markers in {marks}')
        if stray := scratch(ch): raise SystemExit(f'NOT SUBMITTED: {stray} belong to no unit in config/units*.json and nothing includes them. Scratch files go to build/x or near/')
        gone = [r for r in ch if not (ROOT / r).exists()]; said = ' '.join(a[1:])
        if lost := [r for r in gone if Path(r).name not in said]: raise SystemExit(f'NOT SUBMITTED: this would delete {lost} from the main tree. If that is meant, name every file in the note; otherwise copy them back from {MAIN}')
        ok, new, size = check(True)
        if not ok: print('NOT SUBMITTED: the check failed'); return 1
        ch = changed()
        for r in ch:
            v = text(ROOT / r)
            for top in (MAIN, BASE):
                if v is None: patient((top / r).unlink, True)
                else: put(top / r, v)
        with open(LANES / 'log.jsonl', 'a') as f: f.write(json.dumps({'at': datetime.datetime.now().isoformat(timespec='seconds'), 'lane': json.loads(MARK.read_text())['name'], 'new': len(new), 'bytes': size, 'files': len(ch), 'note': ' '.join(a[1:])}) + '\n')
        print(f'SUBMITTED {len(new)} new functions, {size} bytes, {len(ch)} files'); return 0


if __name__ == '__main__':
    try: sys.exit(main(sys.argv[1:]))
    except Exception:
        if 'submit' in sys.argv: print('NOT SUBMITTED: the tool failed, see the error')
        raise
