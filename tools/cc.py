"""Isolated, pinned Visual C++ 6.0 SP5 + Processor Pack compile. build(src, flags) -> object bytes (always fresh)."""
import hashlib, json, os, shutil, subprocess, sys, tempfile
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
LOCK = ROOT / 'config/toolchain.json'
TREE = Path('C:/tools/msvc6_sp5_pp')
TREES = {'@sp5': Path('C:/tools/msvc6_sp5'), '@sp4': Path('C:/tools/msvc6_sp4')}      # other compilers a profile names by its first word (granny.dll: tools/match.py PROFILES)
PINNED = ['VC98/BIN/CL.EXE', 'VC98/BIN/C1.DLL', 'VC98/BIN/C1XX.DLL', 'VC98/BIN/C2.DLL', 'VC98/BIN/LINK.EXE', 'VC98/BIN/LIB.EXE', 'VC98/LIB/MSVCRT.LIB', 'VC98/LIB/LIBCMT.LIB']


def sha(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def check_pins():
    want = json.loads(LOCK.read_text())['files']
    for f in PINNED:
        if sha(TREE / f) != want[f]: raise SystemExit(f'{f}: hash differs from config/toolchain.json')
    for t, fs in json.loads(LOCK.read_text())['trees'].items():
        for f, h in fs.items():
            if sha(TREES[t] / f) != h: raise SystemExit(f'{t} {f}: hash differs from config/toolchain.json')


def compiler(flags, tree=TREE):
    """(tree, flags without the tree's name)"""
    t = [f for f in flags if f[:1] == '@']; return (TREES[t[0]] if t else tree), [f for f in flags if f[:1] != '@']


def env(tmp, tree=TREE, include=()):
    keep = {k: v for k, v in os.environ.items() if k.upper() in ('SYSTEMROOT', 'WINDIR', 'COMSPEC')}
    b = tree / 'VC98/BIN'
    return {**keep, 'PATH': f"{b};{tree / 'COMMON/MSDEV98/BIN'};{os.environ['SystemRoot']}\\System32", 'TMP': str(tmp), 'TEMP': str(tmp),
            'INCLUDE': ';'.join(map(str, [*include, tree / 'VC98/INCLUDE'])), 'LIB': str(tree / 'VC98/LIB')}


class CompileError(Exception): pass


def build(src, flags, include=(ROOT / 'src', ROOT / 'src/include'), tree=TREE, name=None, asm=False):
    """src: Path or source text. Returns object bytes (and the listing text with asm=True)."""
    (ROOT / 'build/tmp').mkdir(parents=True, exist_ok=True); tree, flags = compiler(flags, tree)
    # CL with -YX stops with an internal error (msc1.cpp, line 1794) if its working directory has a name of more than about 50 characters
    d = Path(tempfile.mkdtemp(dir=None if '-YX' in flags else ROOT / 'build/tmp'))
    try:
        if isinstance(src, Path): s = src.resolve(); include = (s.parent, *include)
        else: s = d / (name or 't.cpp'); s.write_text(src, encoding='latin1')
        a = [str(tree / 'VC98/BIN/CL.EXE'), '/nologo', '/c', *flags, f'/Fo{d / "o.obj"}'] + ([f'/FAcs', f'/Fa{d / "o.asm"}'] if asm else []) + [str(s)]
        r = subprocess.run(a, env=env(d, tree, include), cwd=d, capture_output=True, text=True, errors='replace', stdin=subprocess.DEVNULL)
        if r.returncode or not (d / 'o.obj').exists(): raise CompileError(''.join(x for x in (r.stdout + r.stderr).splitlines(True) if ': warning C' not in x))
        o = (d / 'o.obj').read_bytes()
        return (o, (d / 'o.asm').read_text(errors='replace')) if asm else o
    finally: shutil.rmtree(d, ignore_errors=True)


if __name__ == '__main__' and sys.argv[1:] == ['--lock']:
    LOCK.write_text(json.dumps({**json.loads(LOCK.read_text()), 'tree': str(TREE), 'files': {f: sha(TREE / f) for f in PINNED}, 'trees': {t: {f: sha(p / f) for f in PINNED[:4]} for t, p in TREES.items()}}, indent=1) + '\n'); print(LOCK.read_text())
