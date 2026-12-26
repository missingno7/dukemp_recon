"""Does the program run at all, without any file of the game? For systems where the game cannot be brought to, as the build servers of .github/workflows/port.yml.

  python -I port/tests/empty.py PROGRAM

Makes a folder with a few lines of our own in the place of the game's settings and starts the program with it. All modules of the engine load, every class registers, a window with OpenGL
and the sound open, and after two seconds the console command quit ends it. There is no picture to judge: that needs the game (port/tests/run.py)."""
import os, re, subprocess, sys, tempfile
from pathlib import Path

FILES = {'game/prism3d.ini': 'duke', 'game/sys/sys.ini': 'sys/loaders\nsys/gl\nsys/ds8', 'game/duke/sys/sys.ini': 'sys/skmod\nduke/sys/duke_base', 'game/duke/init.cfg': 'uset r_device "gl"\nuset r_mode "640x480x32"', 'home/script.txt': '2000 quit'}
MODULES = ['sys/loaders', 'sys/gl', 'sys/ds8', 'sys/skmod', 'duke/sys/duke_base', 'sys/client', 'sys/input']


def main():
    exe = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as t:
        for n, x in FILES.items(): p = Path(t, n); p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(x.replace('\n', '\r\n').encode() + b'\r\n')
        try: r = subprocess.run([str(exe)], cwd=Path(t, 'home'), env={**os.environ, 'DUKEMP_DATA': str(Path(t, 'game')), 'DUKEMP_SCRIPT': 'script.txt', 'DUKEMP_WINDOW': '640x480'}, capture_output=True, timeout=60); code = r.returncode; said = (r.stdout + r.stderr).decode(errors='replace')
        except subprocess.TimeoutExpired as e: code = 'none, it hangs'; said = ((e.stdout or b'') + (e.stderr or b'')).decode(errors='replace')
        p = Path(t, 'home/prism3d.log'); log = p.read_text(encoding='latin1') if p.exists() else ''
    missing = [m for m in MODULES if f'<sys> linking {m}\n' not in log.replace('\r', '')]; classes = log.count('<cor> class '); gl = re.findall(r'<gl> (.*, .*|drawing with .*)', log)
    checks = [(code == 0, f'exit code {code}'), (not missing, f'modules loaded{", without " + ", ".join(missing) if missing else ""}'), (classes == 273, f'{classes} classes registered'), ('mode init finished' in log, 'OpenGL: ' + '; '.join(gl)), ('<sys> shutting down' in log, 'ended in order')]
    for ok, what in checks: print('ok    ' if ok else 'FAILED', what)
    if not all(ok for ok, _ in checks): print(*said.splitlines()[-40:], '--- prism3d.log', *[l for l in log.splitlines() if '<cor> class' not in l][-60:], sep='\n'); return 1


if __name__ == '__main__': sys.exit(main())
