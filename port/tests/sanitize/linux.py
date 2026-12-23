"""Runs the program of toolchain-linux.cmake (MemorySanitizer or ThreadSanitizer) in Linux, also that of Windows (WSL), and lists what it reports. It draws nothing and does not wait, so it is fast.

  cmake -S port -B ~/lin_memory -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/tests/sanitize/toolchain-linux.cmake -DDUKEMP_SAN=memory -DCMAKE_BUILD_TYPE=RelWithDebInfo;  ninja -C ~/lin_memory main
  python3 port/tests/sanitize/linux.py ~/lin_memory/dukemp GAME [menu fight saves levels e01p01_a01 ...]      GAME: folder with the files of the game, better not on the disk of Windows

A place in the source counts once; reports from inside the libraries of the system are left out, MemorySanitizer cannot see what those write.
"""
import argparse, collections, os, re, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent)); import sanitize
from run import MENU, level_names
# Places that the original has as well and that can do no harm: (place, something in the calls that led there, why)
KNOWN = [('granny/texture.cpp:6', '', 'a picture that was not understood has no layout, and nobody asks whether it has alpha'),
         ('granny/splay_tree.h', 'skmod_alloc', 'skmod_alloc unlocks a state that it has never locked; granny compares the address and refuses'),
         ('p3shared/rgb_stream.cpp:48', '', 'the colour of a new particle of particle_dust_gen_e, for its first frame'),
         ('port/platform/sound.cpp', 'snd_update_hw_data', 'the first of several settings of a new sound, before it is played'),
         ('port/platform/sdl_window.cpp:124', '', 'an event that SDL has written, unseen'),
         ('port/platform/render.cpp:1067', '', 'actor_camera_e loads arrow_ground.shd by drawing it without its colour, too small to be seen'),
         ('prism3d/vfs_os.cpp:84', '', 'names are saved with all that lies behind their end'),
         ('prism3d/spawner.cpp:671', '', 'the name of a new entity that has none, compared with that of another'),
         ('physics', 'init()', 'a new object looks for the ground while the player, also new, has no place yet'), ('p3shared/vmath.cpp', 'init()', 'the same'),
         ('prism3d/rend_if.cpp', '', 'the middle of a piece of rend_cache_render() without the flag for it: only the order of drawing among equals'),
         ('p3shared/matrix.cpp', 'rend_translucent_insert', 'the same'), ('p3/p3_asm.h:8', 'rend_translucent_insert', 'the same'),
         ('player_state_3.cpp:54', '', 'the highest place of a fall; nobody reads it'),
         ('wave_effector_e.cpp:118', '', 'whether a mesh is seen, before the first picture says so'),
         ('particle_system.cpp:531', '', 'the size of an effect that has no middle; only actor_debris_e asks for the size, and sets the middle'),
         ('boss_mechnukem_head_e.cpp', 'boss_mechnukem_head_e::', 'its state is set by set_state(), unless the memory happens to have the same number'), ('mechnukem_crane_e.cpp', '', 'the same'),
         ('breakable_obstacle_e.cpp:179', '', 'a byte that is only saved and loaded'),
         ('security_camera_e.cpp', 'security_camera_e::c_handler', 'the place at the time before, on the first call; it has not been there, and the camera has already been put to its place'),
         ('p3shared/r_device.cpp:336', '', 'the mask for clear() before the first frame, which the port does not use')]


def reports(text):
    for b in re.split(r'(?m)^(?:==\d+==)?WARNING: \w+Sanitizer: ', text)[1:]:
        b = re.sub(r'(?m)(?:/\S*?)?/(src|port)/', r'\1/', re.sub(r'0x[0-9a-f]+ in ', '', re.split(r'(?m)^SUMMARY', b)[0])); parts = re.split(r'\n\s*\n', b)
        calls = [c for c in re.findall(r'#\d+ (.*)', parts[0]) if not re.search(r'interceptor|sanitize/linux\.cpp|/dukemp\+', c)]
        if calls and '.so' not in calls[0]: yield re.sub(r'.* (\S+?:\d+)(:\d+)?$', r'\1', calls[0]), b.split('\n')[0], calls, ' '.join(parts[-1].split())


def one(a, name):
    script, args = sanitize.RUNS[name] if name in sanitize.RUNS else (MENU + f'5000 map {name}\n' + '\n'.join(f'{6000 + int(l.split()[0])} {l.split(" ", 1)[1]}' for l in ('4500 give health 1000\n4600 give all\n' + sanitize.WALK).splitlines() if int(l.split()[0]) < 16000) + '\n22500 quit\n', [])
    d = Path.home() / 'run' / f'{Path(a.program).parent.name}_{name}'; subprocess.run(['rm', '-rf', d]); d.mkdir(parents=True); (d / 'script.txt').write_text(script); begin = time.time()
    env = {**os.environ, 'DUKEMP_DATA': str(Path(a.game).resolve()), 'DUKEMP_HIDDEN': '1', 'DUKEMP_WINDOW': '640x480', 'SDL_VIDEO_DRIVER': 'dummy', 'SDL_AUDIO_DRIVER': 'dummy', 'DUKEMP_SCRIPT': 'script.txt', 'DUKEMP_STEP': str(a.step),
           'MSAN_OPTIONS': 'halt_on_error=0:exit_code=0', 'TSAN_OPTIONS': 'halt_on_error=0:exitcode=0:second_deadlock_stack=1'}
    with open(d / 'stderr.txt', 'w') as e, open(d / 'stdout.txt', 'w') as o:
        try: code = subprocess.run([a.program, *args], cwd=d, env=env, stdout=o, stderr=e, timeout=a.time).returncode
        except subprocess.TimeoutExpired: code = 'none, too late'
    log = d / 'prism3d.log'; errors = [l for l in (log.read_text(errors='replace').splitlines() if log.exists() else ['no log']) if 'ERROR' in l or l == 'no log']
    return name, code, time.time() - begin, list(reports((d / 'stderr.txt').read_text(errors='replace'))), errors


def main():
    p = argparse.ArgumentParser(); p.add_argument('program'); p.add_argument('game'); p.add_argument('names', nargs='*'); p.add_argument('--jobs', type=int, default=4); p.add_argument('--calls', type=int, default=6)
    p.add_argument('--time', type=int, default=900); p.add_argument('--step', type=int, default=33333); a = p.parse_args(); a.program = str(Path(a.program).resolve())
    names = [n for x in a.names or ['menu', 'fight', 'saves'] for n in (level_names(argparse.Namespace(data=Path(a.game))) if x == 'levels' else [x])]; found = {}; ok = True
    with ThreadPoolExecutor(a.jobs) as pool:
        for name, code, seconds, l, errors in pool.map(lambda n: one(a, n), names):
            l = [x for x in l if not any(k in x[0] and any(c in y for y in x[2]) for k, c, _ in KNOWN)]; ok &= code == 0 and not l; print(f'{name}: exit code {code} after {seconds:.0f} s, {len(l)} reports, errors {errors[:2]}', flush=True)
            for place, kind, calls, origin in l: x = found.setdefault(place, [0, set(), kind, calls, origin]); x[0] += 1; x[1].add(name)
    for place, (n, runs, kind, calls, origin) in sorted(found.items(), key=lambda x: -x[1][0]):
        print(f'\n{n} x {place}  {kind}  ({len(runs)} runs: {" ".join(sorted(runs)[:4])})', *('      ' + c[:160] for c in calls[:a.calls]), '   ' + origin[:500], sep='\n')
    sys.exit(not ok)


if __name__ == '__main__': main()
