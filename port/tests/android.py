"""Checks of the Android app in an emulator (or on a device) that adb reaches.  python -I port/tests/android.py [--serial emulator-5580] [--apk APK] [--data assets/gog] [screen ...]

Installs the debug APK, brings the data of the game into the app's own folder with adb (only the first time) and starts the app with the variables of
port/tests/run.py. The pictures are compared with those of the PC program, which must be built. How to make and start the emulator: port/docs/BUILD.md.
"""
import argparse, os, re, shutil, subprocess, sys, time
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, str(Path(__file__).resolve().parent)); import run
from run import ROOT, MAIN, MENU, difference, picture
APP = 'org.dukemp.port'; HOME = f'/sdcard/Android/data/{APP}/files'; GAME = HOME + '/game'
OUT = ROOT / 'build/run/tests/android'
CHECKS = {}


def check(f): CHECKS[f.__name__] = f; return f


class Phone:
    def __init__(self, a): self.adb_exe = str(Path(os.environ.get('ANDROID_HOME') or Path(os.environ['LOCALAPPDATA']) / 'Android/Sdk') / 'platform-tools/adb'); self.serial = a.serial; self.a = a

    def adb(self, *args, ok=False):
        r = subprocess.run([self.adb_exe, '-s', self.serial, *map(str, args)], capture_output=True)
        if r.returncode and not ok: raise SystemExit(f'adb {args}: {(r.stderr + r.stdout).decode(errors="replace")}')
        return r.stdout.decode(errors='replace').strip()

    def shell(self, command): return self.adb('shell', command, ok=True)

    def own(self):
        """Android 11 and 12 keep the shell out of the folder of an app: there `adb root` first (an emulator without Play Store), and what the shell made has to belong to the app"""
        if self.shell('id -u') == '0':
            user = re.search(r'userId=(\d+)', self.shell(f'dumpsys package {APP}'))[1]; self.shell(f'chown -R {user}:{user} {HOME[:-6]}; chmod -R a+rwX {HOME[:-6]}; restorecon -RF /data/media/0/Android/data/{APP}')

    def prepare(self):
        self.adb('install', '-r', self.a.apk); self.shell('settings put secure immersive_mode_confirmations confirmed')     # else a dialog of the system covers the first start
        w, h = map(int, re.findall(r'(\d+)x(\d+)', self.shell('wm size'))[-1]); self.width, self.height = max(w, h), min(w, h); self.size = {'DUKEMP_WINDOW': f'{self.width}x{self.height}'}     # for the PC program
        if not self.shell(f'ls {GAME}/duke/base/db_e08.zipfs 2>/dev/null'): self.push(GAME)

    def push(self, folder):
        """The files that the app itself would copy, port/android GameFiles.java"""
        self.shell(f'mkdir -p {folder}/sys'); self.adb('push', self.a.data / 'prism3d.ini', folder + '/'); self.adb('push', self.a.data / 'sys/sys.ini', folder + '/sys/')
        self.adb('push', self.a.data / 'duke', folder + '/'); self.shell(f'rm -f {folder}/duke/sys/*.dll; find {folder} -type d | xargs chmod 777')     # the folders are those of the shell: an app that never ran before could not read them
        self.own()

    def place(self, x, y):
        """Place on the 2D layer, 640x480 in the middle -> pixel of the screen"""
        s = min(self.width / 640, self.height / 480); return round((self.width - 640 * s) / 2 + x * s), round((self.height - 480 * s) / 2 + y * s)

    def tap(self, x, y): self.shell('input tap {} {}'.format(*self.place(x, y)))

    def control(self, x, y):
        """Place in the table of port/engine/touch.cpp -> pixel of the screen (hole of the camera on the left, landscape)"""
        cut = [int(n) for n in re.findall(r'\d+', (re.findall(r'DisplayCutout\{insets=Rect\(([^)]*)\)', self.shell('dumpsys window displays')) or ['0, 0 - 0, 0'])[-1])]
        return round(cut[0] + x * self.height if x > 0 else self.width - cut[2] + x * self.height), round(self.height - y * self.height if y > 0 else -y * self.height)

    def find(self, text, seconds=10, whole=True):
        """Middle of the thing on the screen of the system that shows the text"""
        end = time.time() + seconds
        while time.time() < end:
            self.shell('uiautomator dump /sdcard/window.xml')
            for node in re.findall(r'<node [^>]*>', self.shell('cat /sdcard/window.xml')):
                shown = re.search(r' text="([^"]*)"', node)[1].lower(); b = [int(n) for n in re.findall(r'\d+', re.search(r'bounds="([^"]*)"', node)[1])]
                if text.lower() == shown or not whole and text.lower() in shown: return (b[0] + b[2]) // 2, (b[1] + b[3]) // 2

    def pick(self):
        """Through the picker of the system to the folder of the check setup; the second time the picker starts in it"""
        for text in ('Choose the folder', 'Download', 'DukeMP test', 'Use this folder', 'Allow'):
            at = self.find(text, 60)     # the dump waits until the system is idle, which takes a while after the big copy
            for _ in range(5):     # and the picker turns the screen: the tap has to wait until the thing stays where it is
                before, at = at, at and self.find(text, 10)
                if at == before: break
            if not at: self.screen('picker'); print('       not on the screen:', text, '(picker.png)', flush=True); return False
            self.shell('input tap {} {}'.format(*at)); time.sleep(1.5)
        return True

    def pid(self): return self.shell(f'pidof {APP}')

    def start(self, script='', env={}):
        """Starts the app from nothing; script and env as in run.py"""
        self.shell(f'am force-stop {APP}; rm -rf {HOME}/duke {HOME}/*.ppm {HOME}/prism3d.log; logcat -c')
        if script: (OUT / 'script.txt').write_text(script, newline='\n'); self.adb('push', OUT / 'script.txt', HOME + '/script.txt'); env = {'DUKEMP_SCRIPT': 'script.txt', **env}; self.own()
        self.shell(f'am start -W -n {APP}/.GameActivity ' + ' '.join(f'--es {k} {v}' for k, v in env.items())); self.began = time.time()

    def end(self, seconds=30):
        """Waits until the program has ended; True: by itself and without a crash"""
        while self.pid() and time.time() < self.began + seconds: time.sleep(0.3)
        self.took = time.time() - self.began; running = bool(self.pid()); self.shell(f'am force-stop {APP}')
        self.crash = self.adb('logcat', '-d', '-b', 'crash'); self.log = self.shell(f'cat {HOME}/prism3d.log')
        return not running and 'Fatal signal' not in self.crash and 'FATAL' not in self.crash and '<sys> shutting down' in self.log

    def wait(self, text, seconds=30):
        """Until the log of the engine has the text"""
        end = time.time() + seconds
        while time.time() < end:
            if text in self.shell(f'cat {HOME}/prism3d.log'): return True
            time.sleep(0.2)
        return False

    def picture(self, name):
        p = OUT / f'{name}.ppm'; p.unlink(missing_ok=True); self.adb('pull', f'{HOME}/{name}.ppm', p, ok=True)
        return p if p.exists() else None

    def screen(self, name): p = OUT / f'{name}.png'; p.write_bytes(subprocess.run([self.adb_exe, '-s', self.serial, 'exec-out', 'screencap', '-p'], capture_output=True).stdout); return p


LEVEL = MENU + '5000 map e01p01_a01\n'     # the camera flies through the level for 10 seconds, then Duke is on the roof


@check
def setup(t):
    """The first start without data: the system's picker for folders. A folder with a file missing gives a message, then the whole one is copied and the game starts"""
    folder = '/sdcard/Download/DukeMP test'; away = HOME + '/game.away'; t.shell(f'am force-stop {APP}; mv {GAME} {away}'); q = f"'{folder}'"
    try:
        t.shell(f"mkdir -p {q}; cp -r {away}/. {q}; mv {q}/duke/base/db_e08.zipfs /sdcard/Download/db_e08.test"); t.start()
        asked = t.pick(); said = t.find('db_e08.zipfs', 30, whole=False); nothing = not t.shell(f'ls -d {GAME} {GAME}.part 2>/dev/null')
        t.shell(f"mv /sdcard/Download/db_e08.test {q}/duke/base/db_e08.zipfs"); t.pick(); copied = t.wait('ui_hdl_mainmenu ui/', 120)
        files = lambda d: set(t.shell(f'cd {d} && find . -type f | sort | xargs cksum').lower().split('\n')); other = files(away) ^ files(GAME)
    finally: t.shell(f"am force-stop {APP}; rm -rf '/sdcard/Download/DukeMP test'; [ -d {GAME} ] && rm -rf {away} || mv {away} {GAME}"); t.own()
    return [(asked, 'the app asks for the folder'), (said and nothing, 'a missing file is named, nothing is left behind'), (not other, 'copied without a difference' if not other else f'differences: {sorted(other)[:6]}'), (copied, 'the game starts to its menu')]


@check
def screen(t):
    """The main menu, next to that of the PC program; taps on QUIT and YES end the app"""
    script = MENU + '5000 shot menu.ppm\n'; step = {'DUKEMP_STEP': '33333'}     # the menu moves: equal steps give the same moment
    pc = run.play(t.a, 'android_pc_menu', script + '5500 quit\n', env={**t.size, **step}); t.start(script, step); there = t.wait('<port> shot'); time.sleep(0.5)
    d = difference(t.picture('menu'), pc.dir / 'menu.ppm', 160); t.tap(320, 392); time.sleep(1.5); t.tap(426, 326); ended = t.end(25)
    return [(there and d < 1, f'menu differs from the PC by {d:.2f} of 255'), (ended, f'taps on QUIT and YES: ended after {t.took:.1f} s'), ('shader:' not in t.log and 'program:' not in t.log, 'all shaders built')]


@check
def level(t):
    """A level by the console command map: loads, flies through it and stands as on the PC, saves its state"""
    script = LEVEL + '8000 shot flight.ppm\n19000 shot level.ppm\n19500 quit\n'; step = {'DUKEMP_STEP': '50000'}     # equal steps: the same moment on both, however slow the emulator is
    with ThreadPoolExecutor(2) as ex: pc = ex.submit(run.play, t.a, 'android_pc_level', script, 90, {**t.size, **step}); t.start(script, step); ok = t.end(150); pc = pc.result()
    d, f = (difference(t.picture(n), pc.dir / f'{n}.ppm') for n in ('level', 'flight')); state = t.shell(f'ls {HOME}/duke/base/state')
    return [(ok, f'ended by itself after {t.took:.1f} s'), (picture(pc.dir / 'level.ppm')[2] > 3000 and d < 3 and f < 8, f'pictures differ from the PC by {f:.2f} (camera moves) and {d:.2f} of 255'), ('e01p01_a01.msv' in state, 'state of the level saved')]


@check
def touch(t):
    """Real touches in the level: the cross walks to the right, the menu button opens the menu and a tap closes it"""
    t.start(LEVEL + '18900 where where.txt\n19000 shot stand.ppm\n34000 shot still.ppm\n34100 where\n38000 shot menu.ppm\n38500 quit\n'); t.wait('shot stand.ppm'); time.sleep(0.5); t.screen('controls')
    h = t.height; x, y = t.control(0.22, 0.26); t.shell(f'input swipe {x} {y} {x + round(0.15 * h)} {y} 2500'); t.wait('shot still.ppm'); time.sleep(0.5); t.shell('input tap {} {}'.format(*t.control(0.10, -0.10))); ok = t.end(60)
    p = {n: t.picture(n) for n in ('stand', 'still', 'menu')}; menu = difference(p['still'], p['menu'])
    at = [tuple(map(float, l.split())) for l in t.shell(f'cat {HOME}/where.txt').splitlines()]; walked, still = (at[-1][1] - at[0][1], abs(at[-1][1] - at[-20][1])) if len(at) > 60 else (0, 999)     # the camera and the pig cop move on, Duke must not
    return [(ok, 'ended by itself'), (walked > 100 and still < 1, f'finger on the cross: Duke walks {walked:.0f} to the right, and {still:.1f} in the last 20 frames after lifting'), (menu > 4 and 'menu' in t.log.split('shot still.ppm')[-1], f'menu button: {menu:.1f}')]


@check
def results(t):
    """The end of a part: "press any key" takes a tap in the middle of the screen, and the next part begins"""
    t.start(MENU + '5000 map e01p01_a02\n16000 put 8068 -1690 128\n28000 shot results.ppm\n55000 quit\n'); there = t.wait('shot results.ppm', 60); time.sleep(0.5); before = "e01p02_a01" in t.shell(f'cat {HOME}/prism3d.log')
    t.shell(f'input tap {t.width // 2} {t.height // 3}'); time.sleep(0.5); ok = t.end(90); t.picture('results')
    return [(ok and there, f'ended by itself after {t.took:.1f} s'), (not before and 'e01p02_a01' in t.log, 'a tap on the results leads to the next part')]


@check
def options(t):
    """Graphics options with a finger: no VSYNC and no FULLSCREEN here; widescreen view to its end, frame limit once, the filter twice to ANISOTROPIC, ACCEPT; all are kept"""
    t.start(MENU + '4000 ui s menu_graphics:screen:ui_hdl_options_graphics ui/scripts/scr_options_graphics.sc\n6000 shot options.ppm\n16000 shot options_changed.ppm\n26000 quit\n'); t.wait('shot options.ppm'); time.sleep(0.5)
    t.tap(503, 142); time.sleep(1); t.tap(370, 294); time.sleep(1); t.tap(370, 358); time.sleep(1); t.tap(370, 358); t.wait('shot options_changed.ppm'); time.sleep(0.5); t.tap(560, 434); ok = t.end(60); t.picture('options'); t.picture('options_changed')
    kept = dict(re.findall(r'uset (\w+) "(.*?)"', t.shell(f'cat {HOME}/duke/base/config.cfg')))
    return [(ok, f'ended by itself after {t.took:.1f} s'), (kept.get('r_widescreen') == '100' and kept.get('r_maxfps') == '30' and kept.get('gl_tex_filter') == '6', f"kept: widescreen view {kept.get('r_widescreen')}, frame limit {kept.get('r_maxfps')}, filter {kept.get('gl_tex_filter')}")]


@check
def pause(t):
    """Home button in a level: the clock of the engine stands still, the settings are saved, and the level goes on after the return. Nobody shoots at Duke in this one"""
    t.start(MENU + '5000 map e01p01_a02\n20000 shot before.ppm\n28000 shot after.ppm\n28500 quit\n'); there = t.wait('shot before.ppm', 60); time.sleep(0.5); config = f'stat -c %s {HOME}/duke/base/config.cfg 2>/dev/null'
    t.shell('input keyevent HOME'); time.sleep(4); log = t.shell(f'cat {HOME}/prism3d.log'); saved = int(t.shell(config) or 0); time.sleep(12)     # Android takes 1 or 2 seconds until it stops the app
    still = log == t.shell(f'cat {HOME}/prism3d.log') and 'shot after.ppm' not in log; t.shell(f'am start -n {APP}/.GameActivity'); ok = t.end(60); d = difference(t.picture('before'), t.picture('after'))
    return [(there and still, 'the engine stands still in the background'), (saved > 500, f'settings saved: {saved} bytes'), (ok and t.took > 40, f'went on and ended after {t.took:.1f} s'), (d < 3, f'picture before and after differs by {d:.2f} of 255')]


@check
def lost(t):
    """The GL context is lost: window and textures are made again"""
    t.start(LEVEL + '18000 shot before.ppm\n18500 lost\n21000 shot after.ppm\n21500 quit\n', {'DUKEMP_STEP': '50000'}); ok = t.end(90); d = difference(t.picture('before'), t.picture('after'))
    return [(ok, f'ended after {t.took:.1f} s'), (d < 3, f'picture before and after differs by {d:.2f} of 255')]


@check
def back(t):
    """The Back button is Escape and does not close the app"""
    t.start(MENU + '5000 bind_cmd esc "echo back is escape" 1\n12000 quit\n'); said = lambda log: len(re.findall(r' : echo back is escape\r?$', log, re.M)); t.wait('bind_cmd esc', 15); time.sleep(1)
    before = said(t.shell(f'cat {HOME}/prism3d.log')); t.shell('input keyevent BACK'); time.sleep(1); alive = bool(t.pid()); ok = t.end(20)
    return [(alive and ok, f'app goes on; ended by quit after {t.took:.1f} s'), ((before, said(t.log)) == (0, 1), 'the engine got Escape once')]


def main():
    p = argparse.ArgumentParser(); p.add_argument('names', nargs='*'); p.add_argument('--serial', default='emulator-5580'); p.add_argument('--data', type=Path, default=MAIN / 'assets/gog')
    p.add_argument('--exe', type=Path, default=ROOT / 'build/run/pc/dukemp.exe'); p.add_argument('--window', default='640x480'); p.add_argument('--apk', type=Path, default=ROOT / 'build/run/android/gradle/outputs/apk/debug/dukemp-debug.apk'); a = p.parse_args(); ok = True
    OUT.mkdir(parents=True, exist_ok=True); t = Phone(a); t.prepare()
    for n in a.names or CHECKS:
        for good, text in CHECKS[n](t): ok &= bool(good); print('ok    ' if good else 'FAILED', n + ':', text, flush=True)
    sys.exit(not ok)


if __name__ == '__main__': main()
