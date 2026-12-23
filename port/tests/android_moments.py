"""The Android app at bad moments: leaves and returns while it loads, shows a film, saves or fights, is turned, resized or ended there, has no sound, no room to write,
or files that are damaged.  python -I port/tests/android_moments.py [loading film saving fight turn setting ended silent full blocked]   Emulator and options: android.py; about ten minutes.

The clock of the app has equal steps (DUKEMP_STEP), so that a slow computer changes nothing but the time a check takes.
"""
import random, re, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent)); import android, run
from android import APP, GAME, HOME, LEVEL, OUT, Phone
from run import MENU, picture
android.CHECKS.clear(); check = android.check; STEP = {'DUKEMP_STEP': '66667'}; SLOW = 5     # the limits hold for a computer that has much else to do
FIGHT = LEVEL + '16000 key 0x39\n17000 give all\n17100 give health 1000\n' + ''.join(f'{18000 + 600 * i} {c}\n' for i, c in enumerate(('keydown 0xcd', 'spawn scripts/monster/monst_pigcop1.sc:monst_pigcop1', 'keydown 0x1d', 'key 0x39', 'keyup 0xcd', 'keydown 0xcb', 'key 0x39', 'keyup 0x1d', 'keyup 0xcb') * 4))


def away(t, seconds): t.shell('input keyevent HOME'); time.sleep(seconds); t.shell(f'am start -n {APP}/.GameActivity'); time.sleep(0.5)


def whole(t, ok, name='end'):
    """The end of a check: the program ended by itself, without a crash, and its last picture is one of a level"""
    p = t.picture(name); seen = p and picture(p)[2] > 3000
    return [(ok, f'ended by itself after {t.took:.0f} s' if ok else f'did not end well: {t.crash[-300:]} {t.log[-200:]}'), (seen, 'a picture at the end' if seen else 'no picture at the end')]


@check
def loading(t):
    """Home while a level loads, and again while the program starts"""
    out = []
    for where, wait in (('the start', '<sys> linking'), ('the level', ': map e01p01_a01')):
        t.start(LEVEL + '12000 shot end.ppm\n12500 quit\n', STEP); there = t.wait(wait, 40 * SLOW); away(t, 4); out += [(there, f'left while {where} loads')] + whole(t, t.end(120 * SLOW))
    return out


@check
def film(t):
    """Home in the logos, twice, and in the flight through the level"""
    t.start(LEVEL + '7000 shot mark.ppm\n14000 shot end.ppm\n14500 quit\n', STEP); time.sleep(2); away(t, 3); away(t, 2); there = t.wait('shot mark.ppm', 60 * SLOW); away(t, 3); return [(there, 'left in the flight')] + whole(t, t.end(120 * SLOW))


SAVE = MENU + '5000 new 1\n9000 map e01p02_a01\n11000 key 0x1c\n13000 load "My Game" 1 1 1 r\n20000 key 0x39\n24000 give all\n25000 quicksave\n'


@check
def saving(t):
    """Home at the moment of a quick save; the app is ended there by force, and the next start loads that game"""
    size = lambda: t.shell(f'stat -c %s "{HOME}/duke/base/save/my game.sav" 2>/dev/null')
    t.start(SAVE + '27000 quickload 1\n33000 shot end.ppm\n34000 quit\n', STEP); there = t.wait('25000: quicksave', 90 * SLOW) or t.wait(': quicksave', 30 * SLOW); away(t, 4); ok = whole(t, t.end(120 * SLOW)); s = size()
    t.start(SAVE + '60000 quit\n', STEP); t.wait(': quicksave', 90 * SLOW); t.shell('input keyevent HOME'); t.shell(f'am force-stop {APP}'); n = size(); t.shell(f'mkdir -p {HOME}/keep; cp "{HOME}/duke/base/save/my game.sav" {HOME}/keep/')
    keep = t.shell; t.start('', STEP); t.shell(f'am force-stop {APP}; mkdir -p {HOME}/duke/base/save; mv {HOME}/keep/* {HOME}/duke/base/save/; rm -rf {HOME}/keep')
    (OUT / 'script.txt').write_text(MENU + '5000 load "my game" 1 1 1 q\n12000 shot end.ppm\n13000 quit\n', newline='\n'); t.adb('push', OUT / 'script.txt', HOME + '/script.txt')
    t.shell(f'rm -f {HOME}/prism3d.log; logcat -c; am start -W -n {APP}/.GameActivity --es DUKEMP_SCRIPT script.txt --es DUKEMP_STEP 66667'); t.began = time.time()
    return [(there and s.isdigit(), f'saved: {s} bytes')] + ok + [(n.isdigit(), f'ended by force in the save: {n} bytes')] + whole(t, t.end(120 * SLOW))


@check
def fight(t):
    """Eight times Home and back at random moments of a fight"""
    r = random.Random(3); t.start(FIGHT + '42000 shot end.ppm\n42500 quit\n', STEP); there = t.wait('spawn scripts', 90 * SLOW)
    for _ in range(8): time.sleep(r.uniform(0.1, 1.5)); away(t, r.uniform(0.2, 3))
    return [(there, 'left in the fight')] + whole(t, t.end(150 * SLOW))


@check
def turn(t):
    """The device is turned, and the screen changes its size and density, in a level"""
    t.start(LEVEL + '16000 shot mark.ppm\n45000 shot end.ppm\n45500 quit\n', STEP); there = t.wait('shot mark.ppm', 60 * SLOW); size = re.findall(r'\d+x\d+', t.shell('wm size'))[0]; w, h = map(int, size.split('x'))
    try:
        t.shell('settings put system accelerometer_rotation 0')
        for c in ('settings put system user_rotation 1', 'settings put system user_rotation 3', 'settings put system user_rotation 0', f'wm size {w}x{h * 3 // 4}', 'wm density 300', f'wm size {w * 2 // 3}x{h * 2 // 3}', 'wm size reset', 'wm density reset'): t.shell(c); time.sleep(1.2)
    finally: t.shell('wm size reset; wm density reset; settings put system user_rotation 0; settings put system accelerometer_rotation 1')
    ok = t.end(150 * SLOW); p = picture(t.picture('end')) if t.picture('end') else (0, 0)
    return [(there, 'in the level')] + whole(t, ok) + [((max(p[:2]), min(p[:2])) == (max(w, h), min(w, h)) and p[0] > p[1], f'the last picture has {p[0]} x {p[1]}')]


@check
def setting(t):
    """Night mode, the size of the writing and the language change: none of them may start the program again"""
    t.start(LEVEL + '16000 shot mark.ppm\n36000 shot end.ppm\n36500 quit\n', STEP); t.wait('shot mark.ppm', 60 * SLOW); pid = t.pid()
    try:
        for c in ('cmd uimode night yes', 'settings put system font_scale 1.3', 'cmd uimode night no', 'settings put system font_scale 1.0', f'cmd locale set-app-locales {APP} --locales cs-CZ', f'cmd locale set-app-locales {APP} --locales ""'): t.shell(c); time.sleep(1)
    finally: t.shell(f'cmd uimode night no; settings put system font_scale 1.0')
    same = pid and pid == t.pid(); return [(same, 'the same program')] + whole(t, t.end(150 * SLOW))


@check
def ended(t):
    """The app is ended in the background, by a swipe in the list of apps and by the system that needs memory: it starts anew from its icon, the settings are kept"""
    out = []
    for name in ('swiped away', 'process killed'):
        t.start(LEVEL + '9000 shot mark.ppm\n90000 quit\n', STEP); there = t.wait('shot mark.ppm', 60 * SLOW); old = t.pid(); task = re.search(r'#(\d+) type=standard[^\n]*' + APP, t.shell('dumpsys activity activities')); t.shell('input keyevent HOME'); time.sleep(8)
        t.shell(f'am kill {APP}' if name == 'process killed' else f'am stack remove {task[1] if task else 0}'); end = time.time() + 60
        while old in t.pid().split() and time.time() < end:   # the system does not let an app go that was left only some seconds ago
            time.sleep(1); t.shell(f'am kill {APP}' if name == 'process killed' else 'true')
        gone = old not in t.pid().split(); config = int(t.shell(f'stat -c %s {HOME}/duke/base/config.cfg 2>/dev/null') or 0); crash = t.adb('logcat', '-d', '-b', 'crash')
        t.shell(f'am force-stop {APP}' if not gone else 'true'); t.shell(f'rm -f {HOME}/prism3d.log; am start -n {APP}/.GameActivity'); again = t.wait('ui_hdl_mainmenu ui/', 60 * SLOW)
        out += [(there and gone and config > 500 and not crash.strip(), f'{name}: reached {bool(there)}, gone {gone}, settings of {config} bytes {crash[-200:]}'), (again and t.pid(), 'starts again to its menu')]
    t.shell(f'am force-stop {APP}'); return out


@check
def silent(t):
    """No device for sound"""
    t.start(FIGHT + '42000 shot end.ppm\n42500 quit\n', {**STEP, 'SDL_AUDIO_DRIVER': 'none_such'}); return whole(t, t.end(150 * SLOW))


@check
def full(t):
    """The storage is full when the game saves; the program goes on, and the damaged save does not stop the next one"""
    free = int(t.shell('df -k /sdcard').split('\n')[-1].split()[3])
    t.start(SAVE + '30000 shot mark.ppm\n40000 quicksave\n42000 quickload 1\n48000 load "My Game" 1 1 1 q\n56000 shot end.ppm\n57000 quit\n', STEP); there = t.wait('load My Game', 90 * SLOW)
    try: t.shell(f'fallocate -l {free - 300}K /sdcard/Download/filler; head -c 100M /dev/zero > /sdcard/Download/filler2 2>/dev/null'); left = t.shell('df -k /sdcard').split('\n')[-1].split()[3]; t.wait('shot mark.ppm', 90 * SLOW)
    finally: t.shell('rm -f /sdcard/Download/filler /sdcard/Download/filler2')
    return [(there and int(left) < 500, f'{left} KB free')] + whole(t, t.end(150 * SLOW))


@check
def blocked(t):
    """Nothing can be written: files lie where the folders of the game should be"""
    script = SAVE + '27000 quickload 1\n33000 shot end.ppm\n34000 quit\n'; t.start('', STEP); t.shell(f'am force-stop {APP}; rm -rf {HOME}/duke; echo x > {HOME}/duke; rm -f {HOME}/prism3d.log; mkdir {HOME}/prism3d.log')
    (OUT / 'script.txt').write_text(script, newline='\n'); t.adb('push', OUT / 'script.txt', HOME + '/script.txt'); t.shell(f'am start -W -n {APP}/.GameActivity --es DUKEMP_SCRIPT script.txt --es DUKEMP_STEP 66667'); t.began = time.time()
    while t.pid() and time.time() < t.began + 150 * SLOW: time.sleep(0.5)
    ended = not t.pid(); crash = t.adb('logcat', '-d', '-b', 'crash'); t.shell(f'am force-stop {APP}; rm -rf {HOME}/duke {HOME}/prism3d.log'); return [(ended and not crash.strip(), f'ended by itself {crash[-300:]}'), (t.picture('end') is not None, 'reached the end of the script')]


if __name__ == '__main__': android.main()
