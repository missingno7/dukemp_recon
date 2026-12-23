"""Push main only if the committed state passes the gate (integrator only).

  python -I tools/publish.py [--dry-run]
  python -I tools/publish.py --accept      record the new STRICT functions of the clean export of HEAD, regenerate README.md and commit both; then publish

Exports HEAD into a fresh directory under build/, copies the original modules next to it, runs tools/verify.py, tools/readme.py --check and tools/consistent.py (search and gate
see the same code) there, and pushes exactly that commit if all pass and nothing accepted on origin/main was dropped. Uncommitted work is never tested or pushed. No force push.
"""
import json, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import ROOT, BUILDS, PATHS, MODULES


def git(*a): return subprocess.run(['git', *a], cwd=ROOT, capture_output=True, check=True).stdout


def export(head):
    """HEAD alone in a fresh directory, with the original modules next to it"""
    (ROOT / 'build').mkdir(exist_ok=True); d = Path(tempfile.mkdtemp(prefix='publish_', dir=ROOT / 'build'))
    subprocess.run(['tar', 'xf', '-'], cwd=d, input=git('archive', head), check=True)
    for b in ('gog', 'patch101'):
        for k in MODULES:
            s = ROOT / BUILDS[b] / PATHS[k]
            if s.exists(): t = d / BUILDS[b] / PATHS[k]; t.parent.mkdir(parents=True, exist_ok=True); shutil.copyfile(s, t)
    return d


def accept():
    d = export('HEAD')
    try:
        r = subprocess.run([sys.executable, '-I', 'tools/verify.py', '--accept'], cwd=d, capture_output=True, text=True); print((r.stdout + r.stderr)[-1500:])
        if r.returncode or 'GATE PASS' not in r.stdout: print('NOT ACCEPTED: the gate failed'); return 1
        shutil.copyfile(d / 'config/accepted.json', ROOT / 'config/accepted.json')
    finally: shutil.rmtree(d, ignore_errors=True)
    subprocess.run([sys.executable, '-I', 'tools/readme.py'], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    n = len(json.loads((ROOT / 'config/accepted.json').read_text())) - len(json.loads(git('show', 'HEAD:config/accepted.json')))
    if git('status', '--porcelain', '--', 'config/accepted.json', 'README.md').strip():
        git('commit', '-qm', f'Accept {n} new strict functions\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>', '--', 'config/accepted.json', 'README.md')
    print('accepted', n, 'new'); return 0


def main(a):
    if git('branch', '--show-current').decode().strip() != 'main': raise SystemExit('not on main')
    if '--accept' in a and accept(): return 1
    git('fetch', '-q', 'origin'); head = git('rev-parse', 'HEAD').decode().strip()
    if git('rev-list', f'{head}..origin/main').strip(): raise SystemExit('origin/main has commits that are not here; integrate them first')
    if not git('rev-list', f'origin/main..{head}').strip(): print('nothing to push'); return 0
    acc = lambda r: json.loads(git('show', f'{r}:config/accepted.json')); old, new = acc('origin/main'), acc(head)
    gone = sorted(set(old) - set(new))
    if gone: raise SystemExit(f'{len(gone)} accepted functions of origin/main were dropped, not pushing: {gone[:5]}')
    d = export(head)
    try:
        ps = [subprocess.Popen([sys.executable, '-I', *c], cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) for c in (['tools/verify.py'], ['tools/readme.py', '--check'], ['tools/consistent.py'])]
        out = [p.communicate()[0] for p in ps]
    finally: shutil.rmtree(d, ignore_errors=True)
    print(*[o[-1500:] for o in out], sep='')
    if any(p.returncode for p in ps) or 'GATE PASS' not in out[0]: print('NOT PUSHED: the gate failed on', head[:7]); return 1
    print(f'{len(new) - len(old)} new accepted functions, commit {head[:7]}')
    if '--dry-run' in a: print('dry run, not pushed'); return 0
    git('push', 'origin', f'{head}:refs/heads/main'); print('pushed', head[:7]); return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
