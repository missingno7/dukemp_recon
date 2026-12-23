"""Hours of play with keys pressed at random, but the same for the same number: levels, deaths, saves, menus. Watches the memory, the open files, the time of the frames and the errors in the log.

  python -I port/tests/soak.py EXE GAME [--hours 2] [--seeds 1 2 3 4] [--clock SECONDS]      GAME: folder with the files of the game

The clock runs by frames (DUKEMP_STEP), so with the program for Linux without a sanitizer (sanitize/toolchain-linux.cmake, -DDUKEMP_SAN=none), which draws nothing and does not wait, an hour takes a few minutes.
"""
import argparse, collections, os, random, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent)); from run import ROOT, MENU, level_names
KEYS = [0xcd] * 6 + [0xcb] * 4 + [0x1d] * 5 + [0x2a] * 5 + [0xc8, 0xc8, 0xd0, 0xd0, 0x39, 0x36, 0x38, 0x9d] + list(range(2, 12))     # ways, fire, jump, use, kick, weapons


def script(seed, hours, levels):
    r = random.Random(seed); t = 9000; out = [MENU, '5000 new 1\n']; end = hours * 3600000; saved = 0; say = lambda ms, w: out.append(f'{ms} {w}\n'); counts = collections.Counter()
    while t < end:
        what = r.random()
        if t > 9000 and what < 0.4: say(t, f'load "My Game" {r.randrange(8)} {r.randrange(3)} {r.randrange(3)} r'); counts['parts'] += 1     # only a part that is begun so is a game that can be saved
        elif saved and what < 0.5: say(t, 'load "My Game" 0 0 1 q'); counts['loads'] += 1
        else: say(t, f'map {r.choice(levels)}'); counts['levels'] += 1
        say(t + 2000, 'key 0x1c'); say(t + 6000, 'key 0x39'); t += 7000     # Enter: the question for the name of the game (My Game); space: films
        stop = t + r.randrange(8000, 60000); down = {}
        if r.random() < 0.6: say(t + 10, 'give all')
        while t < stop:
            t += r.randrange(30, 500); k = r.choice(KEYS)
            if k in down: say(t, f'keyup {k}'); del down[k]
            else: say(t, f'keydown {k}'); down[k] = 1
            if r.random() < 0.02: say(t + 5, 'give health 100')
            if r.random() < 0.004: say(t + 5, 'quicksave'); saved += 1; counts['saves'] += 1; t += 1000
            if r.random() < 0.003: say(t + 5, 'save'); say(t + 1500, 'key 0x1c'); saved += 1; counts['saves'] += 1; t += 3000
            if saved and r.random() < 0.004: say(t + 5, 'quickload 1'); counts['loads'] += 1; t += 3000
            if r.random() < 0.004: say(t + 5, 'kill'); counts['deaths'] += 1; t += 4000; say(t, 'key 0x1c'); t += 3000
            if r.random() < 0.004: say(t + 5, 'key 0x01'); say(t + 900, f'key {r.choice((0xd0, 0xc8))}'); say(t + 1500, 'key 0x01'); say(t + 2500, 'key 0x01'); t += 3500; counts['menus'] += 1
        for k in down: say(t, f'keyup {k}')
        t += 200
    out.append(f'{t} quit\n'); return ''.join(out), t / 1000, counts


def state(p):
    """(memory of the process in MB, open files)"""
    if sys.platform != 'win32':
        d = Path(f'/proc/{p.pid}'); m = re.search(r'VmRSS:\s*(\d+)', (d / 'status').read_text()); return int(m[1]) / 1024, len(list((d / 'fd').iterdir()))
    import ctypes; from ctypes import wintypes as w
    class M(ctypes.Structure): _fields_ = [('cb', w.DWORD), ('faults', w.DWORD)] + [(n, ctypes.c_size_t) for n in ('peak', 'set', 'a', 'b', 'c', 'd', 'page', 'peakpage', 'private')]
    m = M(); m.cb = ctypes.sizeof(m); h = w.HANDLE(int(p._handle)); n = w.DWORD(); ctypes.windll.psapi.GetProcessMemoryInfo(h, ctypes.byref(m), m.cb); ctypes.windll.kernel32.GetProcessHandleCount(h, ctypes.byref(n)); return m.private / 1048576, n.value


def one(a, seed):
    levels = level_names(argparse.Namespace(data=Path(a.game))); text, seconds, counts = script(seed, a.hours, levels); d = Path(a.out) / f'soak_{seed}'; shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True); (d / 'script.txt').write_text(text)
    env = {**os.environ, 'DUKEMP_DATA': str(Path(a.game).resolve()), 'DUKEMP_HIDDEN': '1', 'DUKEMP_WINDOW': '640x480', 'SDL_AUDIO_DRIVER': 'dummy', 'DUKEMP_SCRIPT': 'script.txt', 'DUKEMP_STEP': str(a.step), 'DUKEMP_CLOCK': str(a.clock)}
    if sys.platform != 'win32': env['SDL_VIDEO_DRIVER'] = 'dummy'
    begin = time.time(); seen = []; last_size = -1; still = 0
    with open(d / 'stderr.txt', 'w') as e:
        p = subprocess.Popen([str(Path(a.exe).resolve())], cwd=d, env=env, stdout=subprocess.DEVNULL, stderr=e)
        while p.poll() is None:
            time.sleep(a.every)
            try: seen.append((time.time() - begin, *state(p)))
            except (OSError, TypeError): break
            size = (d / 'prism3d.log').stat().st_size if (d / 'prism3d.log').exists() else 0; still = still + a.every if size == last_size and size < 33e6 else 0; last_size = size
            if still > 180: p.kill(); print(f'seed {seed}: nothing in the log for {still:.0f} s, stopped')
        code = p.wait()
    log = (d / 'prism3d.log').read_text(errors='replace').splitlines(); errors = collections.Counter(re.sub(r'\d+', 'N', l.split(' : ', 1)[-1]) for l in log if '*** ERROR' in l); done = [l for l in log if '<port> ' in l]; took = time.time() - begin
    print(f'seed {seed}: exit code {code}, {seconds / 3600:.1f} h of play in {took / 60:.1f} min, {dict(counts)}, log {last_size / 1e6:.1f} MB, last word {done[-1].split(" : ", 1)[-1] if done else None}')
    for part in range(0, 11): s = seen[min(len(seen) * part // 10, len(seen) - 1)] if seen else (0, 0, 0); print(f'   {s[0] / 60:5.1f} min: {s[1]:6.0f} MB, {s[2]} open', end='')
    print(); [print(f'   {n} x {e[:150]}') for e, n in errors.most_common(12)]; sys.stdout.flush(); return code == 0


def main():
    p = argparse.ArgumentParser(); p.add_argument('exe'); p.add_argument('game'); p.add_argument('--hours', type=float, default=2); p.add_argument('--seeds', type=int, nargs='*', default=[1]); p.add_argument('--clock', type=int, default=0)
    p.add_argument('--step', type=int, default=16667); p.add_argument('--every', type=float, default=5); p.add_argument('--out', default=ROOT / 'build/run/tests'); p.add_argument('--jobs', type=int, default=4); a = p.parse_args()
    with ThreadPoolExecutor(a.jobs) as pool: sys.exit(not all(list(pool.map(lambda s: one(a, s), a.seeds))))


if __name__ == '__main__': main()
