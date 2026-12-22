"""Push main only if the committed state passes the gate (integrator only).

  python -I tools/publish.py [--dry-run]

Exports HEAD into a fresh directory under build/, copies the original modules next to it, runs tools/verify.py and tools/readme.py --check there, and pushes
exactly that commit if both pass and nothing accepted on origin/main was dropped. Uncommitted work is never tested or pushed. No force push.
"""
import json, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import ROOT, BUILDS, PATHS, MODULES


def git(*a): return subprocess.run(['git', *a], cwd=ROOT, capture_output=True, check=True).stdout


def main(a):
    if git('branch', '--show-current').decode().strip() != 'main': raise SystemExit('not on main')
    git('fetch', '-q', 'origin'); head = git('rev-parse', 'HEAD').decode().strip()
    if git('rev-list', f'{head}..origin/main').strip(): raise SystemExit('origin/main has commits that are not here; integrate them first')
    if not git('rev-list', f'origin/main..{head}').strip(): print('nothing to push'); return 0
    acc = lambda r: json.loads(git('show', f'{r}:config/accepted.json')); old, new = acc('origin/main'), acc(head)
    gone = sorted(set(old) - set(new))
    if gone: raise SystemExit(f'{len(gone)} accepted functions of origin/main were dropped, not pushing: {gone[:5]}')
    (ROOT / 'build').mkdir(exist_ok=True); d = Path(tempfile.mkdtemp(prefix='publish_', dir=ROOT / 'build'))
    try:
        subprocess.run(['tar', 'xf', '-'], cwd=d, input=git('archive', head), check=True)
        for b in ('gog', 'patch101'):
            for k in MODULES:
                s = ROOT / BUILDS[b] / PATHS[k]
                if s.exists(): t = d / BUILDS[b] / PATHS[k]; t.parent.mkdir(parents=True, exist_ok=True); shutil.copyfile(s, t)
        ps = [subprocess.Popen([sys.executable, '-I', *c], cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) for c in (['tools/verify.py'], ['tools/readme.py', '--check'])]
        out = [p.communicate()[0] for p in ps]
    finally: shutil.rmtree(d, ignore_errors=True)
    print(*[o[-1500:] for o in out], sep='')
    if any(p.returncode for p in ps) or 'GATE PASS' not in out[0]: print('NOT PUSHED: the gate failed on', head[:7]); return 1
    print(f'{len(new) - len(old)} new accepted functions, commit {head[:7]}')
    if '--dry-run' in a: print('dry run, not pushed'); return 0
    git('push', 'origin', f'{head}:refs/heads/main'); print('pushed', head[:7]); return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
