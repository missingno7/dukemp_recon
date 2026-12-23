"""Checks of the port that need the data of the game.  python -I port/tests/run.py [--exe EXE] [--data assets/gog] [start ...]

Each check starts the program in a new folder under build/run/tests; the folder with the data is only read. Without names all checks run but "levels".
"""
import argparse, array, collections, os, re, shutil, subprocess, sys, time, zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
MAIN = next((p for p in (ROOT, *ROOT.parents) if (p / 'assets/gog/duke/base/db_cor.zipfs').exists()), ROOT)   # the tree of a lane has only the programs
CHECKS = {}
MENU = '2500 key 0x01\n'   # Esc: past the logos to the menu; a level loaded before that is replaced by the demo that starts behind them


def picture(p):
    """(width, height, number of colours, part that is not black, mean brightness)"""
    b = p.read_bytes(); w, h = map(int, b.split(b' ', 3)[1:3]); d = b[b.index(b'\n') + 1:]; c = collections.Counter(d[i:i + 3] for i in range(0, w * h * 3, 3))
    return w, h, len(c), 1 - c[b'\0\0\0'] / (w * h), sum(d) / len(d)


def blocks(p, top=0, width=0):
    """Mean of the colours in squares of a twelfth of the height below the row top (of 480): the coarse look of a picture, or of the part of that width in its middle"""
    b = p.read_bytes(); w, h = map(int, b.split(None, 3)[1:3]); d = b[-w * h * 3:]; n = h // 12; top = top * h // 480; left = (w - width) // 2 if width else 0
    return [sum(sum(d[(y * w + x) * 3 + c:(y * w + x + n) * 3:3]) for y in range(y0, y0 + n, 4)) / (n * len(range(0, n, 4))) for y0 in range(top, h - n + 1, n) for x in range(left, w - left - n + 1, n) for c in range(3)]


def difference(p, q, top=0, width=0):
    """Mean difference of the blocks, 0 to 255; 999: a picture is missing. The logo over the menu pulses: top=160 leaves it out"""
    if not p or not q or not p.exists() or not q.exists(): return 999
    a, b = blocks(p, top, width), blocks(q, top, width); return sum(abs(x - y) for x, y in zip(a, b)) / len(a) if len(a) == len(b) else 999


class Run:
    def __init__(self, a, name, args, files={}, env={}, timeout=60):
        self.dir = ROOT / 'build/run/tests' / name; shutil.rmtree(self.dir, ignore_errors=True); self.dir.mkdir(parents=True)
        for f, t in files.items(): p = self.dir / f; p.parent.mkdir(parents=True, exist_ok=True); p.write_text(t, newline='\n')
        t = time.time(); e = {**os.environ, 'DUKEMP_DATA': str(a.data), 'DUKEMP_HIDDEN': '1', 'DUKEMP_WINDOW': a.window, 'SDL_AUDIO_DRIVER': 'dummy', **env}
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


def play(a, name, script, timeout=60, env={}): return Run(a, name, [], {'script.txt': script}, {'DUKEMP_SCRIPT': 'script.txt', **env}, timeout)


TOUCH = ['left', 'right', 'up', 'down', 'right up', 'jump', 'attack', 'kick', 'pipebomb', 'prev', 'next', 'look', 'escape']     # what check_touch in engine/check.cpp does


@check
def touch(a):
    """The controls for fingers: each gives its impulse of input.cfg and nothing else, and nothing when it is let go; none with a gamepad. In the menu a finger is the pointer: QUIT, YES"""
    r = Run(a, 'touch', ['-portcheck'], env={'DUKEMP_TOUCH': '1', 'DUKEMP_TEST_PAD': '1'}); f = r.dir / 'touch.out'; got = f.read_text().splitlines() if f.exists() else []; want = [w + ('| ' if w == 'escape' else ' | ') for w in TOUCH] + ['1 gamepad, controls hidden']
    with ThreadPoolExecutor(2) as ex:
        m = ex.submit(play, a, 'finger', MENU + '4500 touch 0 320 392\n4600 lift 0 320 392\n6500 touch 0 426 326\n6600 lift 0 426 326\n', 20, {'DUKEMP_TOUCH': '1'})
        lost = ex.submit(play, a, 'lost', MENU + '5000 shot before.ppm\n5500 lost\n7500 shot after.ppm\n8000 quit\n'); m, lost = m.result(), lost.result()
    d = difference(lost.dir / 'before.ppm', lost.dir / 'after.ppm', 280)     # below the chosen entry, which pulses like the logo
    return [(got == want, f'{max(len(got) - 1, 0)} touches: ' + ('each its own impulse, hidden with a gamepad' if got == want else str(got))), (m.code == 0, f'finger on QUIT and YES: exit code {m.code} after {m.time:.1f} s'),
            (lost.code == 0 and d < 0.5 and lost.pictures['after'][2] > 300, f'GL context lost: the menu before and after differs by {d:.2f} of 255')]


@check
def screen(a):
    """The start as in the release of GOG, without the question for the CD: three logos, then the main menu, drawn by port/platform/render.cpp"""
    r = play(a, 'screen', '2500 shot logos.ppm\n12000 shot menu.ppm\n12500 quit\n'); shown = []
    for n in ('logos', 'menu'): w, h, colours, lit, mean = r.pictures.get(n, (0,) * 5); shown.append(((w, h) == (640, 480) and colours > 300 and 0.05 < lit < 0.6, f'{n}: {w}x{h}, {colours} colours, {lit:.0%} not black'))
    asked = [l for l in r.log.splitlines() if 'msgbox' in l and 'ui s' in l]
    return [(r.code == 0, f'exit code {r.code}'), *shown, ('ui_hdl_intro' in r.log and 'ui_hdl_mainmenu ui/' in r.log and not asked, 'logos and menu without a question before them'), (bool(r.log) and 'shader:' not in r.log and 'program:' not in r.log, 'all shaders built')]


@check
def input(a):
    """Keyboard, mouse and a gamepad (one that SDL pretends; its left and right do not move the choice, game_callbacks.cpp) choose QUIT in the menu; YES ends the program, NO does not"""
    skip, yes = MENU, '7000 key 0xcb\n7600 key 0x1c\n'; down = lambda key: ''.join(f'{t} key {key}\n' for t in (4500, 4800, 5100)) + '5500 key 0x1c\n'
    pad = ''.join(f'{t} pad 0 {y} 0\n' for i in range(3) for t, y in ((4500 + 400 * i, 1), (4700 + 400 * i, 0))) + '5800 pad 0 0 1\n6000 pad 0 0 0\n'
    with ThreadPoolExecutor(4) as ex:
        k = ex.submit(play, a, 'keyboard', skip + down('0xd0') + yes, 20); n = ex.submit(play, a, 'keyboard_no', skip + down('0xd0') + yes.replace('0xcb', '0xcd') + '9500 quit\n', 20)
        m = ex.submit(play, a, 'mouse', skip + '4500 pointer 320 392\n5000 button 0\n6500 pointer 426 326\n7100 button 0\n', 20)
        p = ex.submit(Run, a, 'gamepad', [], {'script.txt': skip + pad + yes}, {'DUKEMP_SCRIPT': 'script.txt', 'DUKEMP_TEST_PAD': '1'}, 20); k, n, m, p = (x.result() for x in (k, n, m, p))
    return [(n.code == 0 and re.search(r'ui_hdl_quit ui/.*ui_hdl_mainmenu ui/.*<port> \d+: quit', n.log, re.S) is not None, 'NO goes back to the menu'), (p.code == 0, f'gamepad: exit code {p.code} after {p.time:.1f} s'), (k.code == 0, f'keyboard: exit code {k.code} after {k.time:.1f} s'), (m.code == 0, f'mouse: exit code {m.code} after {m.time:.1f} s')]


@check
def frames(a):
    """A walk of one second and a jump are the same at 30 to 240 frames in a second, and the player moves by even steps"""
    script = MENU + '5000 map e01p01_a01\n15000 where where.txt\n16000 keydown 0x1d\n16100 keyup 0x1d\n19000 keydown 0xcd\n20000 keyup 0xcd\n21500 where\n21600 quit\n'; rates = (30, 60, 120, 240); seen = {}; out = []
    with ThreadPoolExecutor(4) as ex: runs = list(ex.map(lambda n: play(a, f'frames_{n}', script, 60, {'DUKEMP_STEP': str(round(1e6 / n))}), rates))
    for n, r in zip(rates, runs):
        f = r.dir / 'where.txt'; p = [tuple(map(float, l.split())) for l in f.read_text().splitlines()] if f.exists() else []
        if r.code or len(p) < 5 * n: out.append((False, f'{n} in a second: exit code {r.code}, {len(p)} frames')); continue
        jump = max(q[2] for q in p) - p[0][2]; walk = p[-1][1] - p[0][1]; moves = [y[1] - x[1] for x, y in zip(p, p[1:]) if y[1] - x[1] > 0.01]
        even = moves[len(moves) // 3:len(moves) * 2 // 3]; spread = (max(even) - min(even)) / (sum(even) / len(even)); seen[n] = jump, walk
        out.append((abs(jump - 99.7) < 4 and abs(walk - 290.3) < 290.3 / n * 1.5 and spread < 0.02, f'{n} in a second: jump {jump:.1f}, walk {walk:.1f}, steps of {sum(even) / len(even):.2f} that differ by {spread:.1%}'))
    return out


@check
def shapes(a):
    """A wide window shows in its middle what one of 4:3 shows, and more beside it; the same after a change of the size while the game runs, and with half the render scale"""
    begin = MENU + '5000 map e01p01_a01\n'; end = '18500 reach\n19000 shot level.ppm\n19500 quit\n'; size = lambda s: {'DUKEMP_WINDOW': s}
    with ThreadPoolExecutor(3) as ex:
        n = ex.submit(play, a, 'shape_43', begin + end, 60, size('960x720')); w = ex.submit(play, a, 'shape_wide', begin + end, 60, size('1600x720'))
        c = ex.submit(play, a, 'shape_changed', begin + '16000 size 1600 720\n17000 uset r_scale 50\n' + end, 60, size('960x720')); n, w, c = (x.result() for x in (n, w, c))
    p, q, r = (x.dir / 'level.ppm' for x in (n, w, c)); wide, changed = difference(p, q, 0, 960), difference(q, r); world = re.findall(r'<gl> picture (\S+), world (\S+)', c.log)
    far = [sum(map(float, m)) for m in (re.findall(r'<port> reach (\S+) (\S+)', x.log)[-1] if '<port> reach' in x.log else (0, 0) for x in (n, w, c))]
    sides = [x for i, x in enumerate(blocks(q)) if not 6 <= i // 3 % 26 < 20] if q.exists() else [0]
    return [(n.code == w.code == c.code == 0, 'three sizes: exit code 0'), (wide < 3 and max(sides) > 60, f'the middle of 1600x720 differs from 960x720 by {wide:.2f} of 255; the sides are filled'),
            (changed < 3 and world and world[-1] == ('1600x720', '800x360'), f'changed while it runs, at a scale of 50: differs by {changed:.2f}, {world[-1:]}'),
            (far[0] > 0 and all(abs(x / far[0] - 5 / 3) < 0.12 for x in far[1:]), f'shots reach the sides of the picture: {far[0]:.0f} from left to right in 4:3, {far[1]:.0f} and {far[2]:.0f} in 1600x720')]


@check
def sound(a):
    """What the mixer gives in the first level (written to a file, nothing is heard): music and sounds on both sides; silence when both are switched off"""
    def loudness(name, commands):
        r = Run(a, name, [], {'script.txt': commands + MENU + '5000 map e01p01_a01\n9500 s_info\n10000 quit\n'}, {'DUKEMP_SCRIPT': 'script.txt', 'SDL_AUDIO_DRIVER': 'disk', 'SDL_AUDIO_DISK_OUTPUT_FILE': 'sound.raw'}, 60)
        raw = r.dir / 'sound.raw'; d = array.array('f', raw.read_bytes() if raw.exists() else bytes(16)); d = d[len(d) // 2 & ~1:]; raw.unlink(missing_ok=True)
        return r, [(sum(x * x for x in d[i::2]) / (len(d) / 2)) ** 0.5 for i in (0, 1)]
    r, (left, right) = loudness('sound', ''); q, silent = loudness('silence', '1000 uset s_music_enabled 0\n1000 uset s_sfx_enabled 0\n'); n = int((re.search(r'Sounds: (\d+)', r.log) or (0, 0))[1])
    return [(r.code == 0 and left > 0.02 and right > 0.02 and left != right, f'level: left {left:.3f}, right {right:.3f}, {n} sounds'), ('<ds8> error' not in r.log and n > 3, 'all sounds read'),
            (q.code == 0 and '<ds8> sound through' in q.log and max(silent) == 0, f'switched off: {max(silent):.3f}')]


def level_names(a):
    return sorted({m[1] for p in (a.data / 'duke/base').glob('*.zipfs') for n in zipfile.ZipFile(p).namelist() if (m := re.match(r'maps/(e\d\dp\d\d_a\d\d)/mesh\.gdt$', n))})


def level(a, name):
    r = play(a, 'level_' + name, MENU + f'5000 map {name}\n11500 shot level.ppm\n12000 quit\n', 90); w, h, colours, lit, mean = r.pictures.get('level', (0,) * 5)
    return (r.code == 0 and colours > 3000 and lit > 0.5, f'{name}: exit code {r.code}, {colours} colours, {lit:.0%} not black, brightness {mean:.0f}')


@check
def first_level(a): return [level(a, 'e01p01_a01')]


@check
def levels(a):
    """All levels, six at a time; about two minutes; only by name"""
    with ThreadPoolExecutor(6) as ex: return list(ex.map(lambda n: level(a, n), level_names(a)))


@check
def format(a):
    """long_format.h, a part of the port for Android only, as a small program of its own"""
    sys.path.insert(0, str(ROOT / 'port/tools')); import survey
    d = ROOT / 'build/run/tests/format'; d.mkdir(parents=True, exist_ok=True); exe = d / 'long_format.exe'
    c = subprocess.run([str(survey.CLANG), '--target=x86_64-w64-mingw32', '--sysroot=C:/msys64/mingw64', '-fuse-ld=lld', '-nostdinc++', '-nostdlib++', str(ROOT / 'port/tests/long_format.cpp'), '-o', str(exe)], capture_output=True, text=True)
    if c.returncode: return [(False, c.stderr[:500])]
    r = subprocess.run([str(exe)], capture_output=True, text=True); return [(r.returncode == 0, r.stdout.strip())]


def main():
    p = argparse.ArgumentParser(); p.add_argument('names', nargs='*'); p.add_argument('--exe', type=Path, default=ROOT / 'build/run/pc/dukemp.exe'); p.add_argument('--data', type=Path, default=MAIN / 'assets/gog'); p.add_argument('--window', default='640x480', help='size of the picture, for the levels'); a = p.parse_args(); ok = True
    for n in a.names or [c for c in CHECKS if c != 'levels']:
        for good, text in CHECKS[n](a): ok &= bool(good); print('ok    ' if good else 'FAILED', n + ':', text)
    sys.exit(not ok)


if __name__ == '__main__': main()
