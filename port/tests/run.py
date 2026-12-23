"""Checks of the port that need the data of the game.  python -I port/tests/run.py [--exe EXE] [--data assets/gog] [start ...]

Each check starts the program in a new folder under build/run/tests; the folder with the data is only read. Without names all checks run but "levels".
"""
import argparse, array, collections, os, re, shutil, subprocess, sys, time, zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
MAIN = next((p for p in (ROOT, *ROOT.parents) if (p / 'assets/gog/duke/base/db_cor.zipfs').exists()), ROOT)   # the tree of a lane has only the programs
CHECKS = {}


def picture(p):
    """(width, height, number of colours, part that is not black, mean brightness)"""
    b = p.read_bytes(); w, h = map(int, b.split(b' ', 3)[1:3]); d = b[b.index(b'\n') + 1:]; c = collections.Counter(d[i:i + 3] for i in range(0, w * h * 3, 3))
    return w, h, len(c), 1 - c[b'\0\0\0'] / (w * h), sum(d) / len(d)


class Run:
    def __init__(self, a, name, args, files={}, env={}, timeout=60):
        self.dir = ROOT / 'build/run/tests' / name; shutil.rmtree(self.dir, ignore_errors=True); self.dir.mkdir(parents=True)
        for f, t in files.items(): p = self.dir / f; p.parent.mkdir(parents=True, exist_ok=True); p.write_text(t, newline='\n')
        t = time.time(); e = {**os.environ, 'DUKEMP_DATA': str(a.data), 'DUKEMP_HIDDEN': '1', 'SDL_AUDIO_DRIVER': 'dummy', **env}
        try: self.code = subprocess.run([str(a.exe), *args], cwd=self.dir, env=e, timeout=timeout, stdout=subprocess.DEVNULL, stderr=(self.dir / 'stderr.txt').open('w')).returncode
        except subprocess.TimeoutExpired: self.code = 'time out'
        self.time = time.time() - t; self.pictures = {q.stem: picture(q) for q in self.dir.glob('*.ppm')}; self.log = (self.dir / 'prism3d.log').read_text(encoding='latin1') if (self.dir / 'prism3d.log').exists() else ''
        self.errors = [l.split(' : ', 1)[-1] for l in self.log.splitlines() if '*** ERROR' in l]


def check(f): CHECKS[f.__name__] = f; return f


@check
def start(a):
    """Milestone b: without a window the program starts, mounts the archives, runs init.cfg, loads all modules and reads files right."""
    where, order = {}, [('db_cor', 0), *[(f'db_e0{i}', 1) for i in range(1, 9)], ('db_p101', 50)]     # duke/init.cfg
    for n, prio in order:
        z = zipfile.ZipFile(a.data / f'duke/base/{n}.zipfs')
        for i in z.infolist():
            if not i.is_dir(): where.setdefault(i.filename.lower().lstrip('/'), []).append((prio, i.file_size, i.CRC))
    names = [n for n in sorted(where) if len({x[0] for x in where[n]}) == len(where[n])]
    pick = [n for n in names if len(where[n]) > 1] + names[::max(1, len(names) // 400)]; pick = list(dict.fromkeys(pick))
    r = Run(a, 'start', ['-portcheck'], {'portcheck.in': ''.join(n + '\n' for n in pick)}); got = {}
    for l in (r.dir / 'portcheck.out').read_text(encoding='latin1').splitlines() if (r.dir / 'portcheck.out').exists() else []: n, *v = l.split('\t'); got[n] = v
    bad = [n for n in pick if got.get(n) != [str((b := max(where[n]))[1]), f'{b[2]:08x}']]
    linked = set(re.findall(r'<sys> linking (\S+)', r.log)); left = [e for e in r.errors if not re.search(r'sys/(gl|dx8|ds8|input)> can.t load library', e)]     # no device modules yet
    optional = re.findall(r'mount \S+ \S+ duke/base/db_lang\.zipfs /\n\S+ : (\*\*\* ERROR \*\*\* mount failed: No such file or directory)', r.log)     # "if present", says init.cfg
    for e in optional: left.remove(e)
    return [(r.code == 0, f'exit code {r.code} after {r.time:.1f} s'), (not bad, f'{len(pick) - len(bad)} of {len(pick)} files of {len(where)} as in the archives ' + ' '.join(f'{n}: {got.get(n)}' for n in bad[:3])),
            ({'sys/loaders', 'sys/skmod', 'duke/sys/duke_base', 'sys/client'} <= linked, f'{len(linked)} modules asked for'), (r.log.count('<cor> class ') > 100, f'{r.log.count("<cor> class ")} classes registered'), (bool(r.log) and not left, f'no error but {len(r.errors)} expected ones' if not left else str(left[:5]))]


def play(a, name, script, timeout=60): return Run(a, name, [], {'script.txt': script}, {'DUKEMP_SCRIPT': 'script.txt'}, timeout)


@check
def screen(a):
    """The first screen of the game (1.0.1 asks for its CD): text and buttons in a frame on black, drawn by port/platform/render.cpp"""
    r = play(a, 'screen', '2500 shot first.ppm\n3000 quit\n'); w, h, colours, lit, mean = r.pictures.get('first', (0,) * 5)
    return [(r.code == 0, f'exit code {r.code}'), ((w, h) == (640, 480) and colours > 300 and 0.35 < lit < 0.6, f'{w}x{h}, {colours} colours, {lit:.0%} not black'), (bool(r.log) and 'shader:' not in r.log and 'program:' not in r.log, 'all shaders built')]


@check
def input(a):
    """Keyboard, mouse and a gamepad (one that SDL pretends; its left and right do not move the choice, game_callbacks.cpp) choose QUIT on that screen; the program ends by itself"""
    k = play(a, 'keyboard', '2000 key 0xcb\n2500 key 0x1c\n', 15); m = play(a, 'mouse', '2000 pointer 165 320\n2500 button 0\n', 15)
    p = Run(a, 'gamepad', [], {'script.txt': '2000 pad 0 -1 0\n2200 pad 0 0 0\n2500 pad 0 0 1\n2700 pad 0 0 0\n'}, {'DUKEMP_SCRIPT': 'script.txt', 'DUKEMP_TEST_PAD': '1'}, 15)
    return [(p.code == 0, f'gamepad: exit code {p.code} after {p.time:.1f} s'), (k.code == 0, f'keyboard: exit code {k.code} after {k.time:.1f} s'), (m.code == 0, f'mouse: exit code {m.code} after {m.time:.1f} s')]


@check
def sound(a):
    """What the mixer gives in the first level (written to a file, nothing is heard): music and sounds on both sides; silence when both are switched off"""
    def loudness(name, commands):
        r = Run(a, name, [], {'script.txt': commands + '1500 map e01p01_a01\n6000 s_info\n6500 quit\n'}, {'DUKEMP_SCRIPT': 'script.txt', 'SDL_AUDIO_DRIVER': 'disk', 'SDL_AUDIO_DISK_OUTPUT_FILE': 'sound.raw'}, 60)
        raw = r.dir / 'sound.raw'; d = array.array('f', raw.read_bytes() if raw.exists() else bytes(16)); d = d[len(d) // 2 & ~1:]; raw.unlink(missing_ok=True)
        return r, [(sum(x * x for x in d[i::2]) / (len(d) / 2)) ** 0.5 for i in (0, 1)]
    r, (left, right) = loudness('sound', ''); q, silent = loudness('silence', '1000 uset s_music_enabled 0\n1000 uset s_sfx_enabled 0\n'); n = int((re.search(r'Sounds: (\d+)', r.log) or (0, 0))[1])
    return [(r.code == 0 and left > 0.02 and right > 0.02 and left != right, f'level: left {left:.3f}, right {right:.3f}, {n} sounds'), ('<ds8> error' not in r.log and n > 3, 'all sounds read'),
            (q.code == 0 and '<ds8> sound through' in q.log and max(silent) == 0, f'switched off: {max(silent):.3f}')]


def level_names(a):
    return sorted({m[1] for p in (a.data / 'duke/base').glob('*.zipfs') for n in zipfile.ZipFile(p).namelist() if (m := re.match(r'maps/(e\d\dp\d\d_a\d\d)/mesh\.gdt$', n))})


def level(a, name):
    r = play(a, 'level_' + name, f'1500 map {name}\n8000 shot level.ppm\n8500 quit\n', 90); w, h, colours, lit, mean = r.pictures.get('level', (0,) * 5)
    return (r.code == 0 and colours > 3000 and lit > 0.5, f'{name}: exit code {r.code}, {colours} colours, {lit:.0%} not black, brightness {mean:.0f}')


@check
def first_level(a): return [level(a, 'e01p01_a01')]


@check
def levels(a):
    """All levels, one after the other in three lines; about a minute; only by name"""
    with ThreadPoolExecutor(3) as ex: return list(ex.map(lambda n: level(a, n), level_names(a)))


@check
def format(a):
    """long_format.h, a part of the port for Android only, as a small program of its own"""
    sys.path.insert(0, str(ROOT / 'port/tools')); import survey
    d = ROOT / 'build/run/tests/format'; d.mkdir(parents=True, exist_ok=True); exe = d / 'long_format.exe'
    c = subprocess.run([str(survey.CLANG), '--target=x86_64-w64-mingw32', '--sysroot=C:/msys64/mingw64', '-fuse-ld=lld', '-nostdinc++', '-nostdlib++', str(ROOT / 'port/tests/long_format.cpp'), '-o', str(exe)], capture_output=True, text=True)
    if c.returncode: return [(False, c.stderr[:500])]
    r = subprocess.run([str(exe)], capture_output=True, text=True); return [(r.returncode == 0, r.stdout.strip())]


def main():
    p = argparse.ArgumentParser(); p.add_argument('names', nargs='*'); p.add_argument('--exe', type=Path, default=ROOT / 'build/run/pc/dukemp.exe'); p.add_argument('--data', type=Path, default=MAIN / 'assets/gog'); a = p.parse_args(); ok = True
    for n in a.names or [c for c in CHECKS if c != 'levels']:
        for good, text in CHECKS[n](a): ok &= bool(good); print('ok    ' if good else 'FAILED', n + ':', text)
    sys.exit(not ok)


if __name__ == '__main__': main()
