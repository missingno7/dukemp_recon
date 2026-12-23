"""Run the built game beside the original. Runtime validation only: nothing here has any say in what counts as STRICT.

  python -I tools/runtest.py setup                    disposable copies of assets/gog in build/run/: orig (as it is) and ours (our modules laid over it; the two DLLs of KEEP stay the original's)
  python -I tools/runtest.py setup --game-dll         the same, with our duke_base.dll too
  python -I tools/runtest.py run WHICH SCENARIO       start build/run/WHICH, play a scenario (tools/runtest_scenarios.py), write build/run/out/WHICH-SCENARIO/
  python -I tools/runtest.py guard                    is assets/gog still the installation that setup saw (hash of every file)?

assets/ is only read. The game keeps everything it writes in its own folder (docs/runtime.md), so a copy is isolated: configuration, saved games, logs. The launcher is never started: it alone uses the registry.
Commands reach the game through a file: F12 is bound to `exec rt.cfg`, which the harness writes. Keys go to the window of the game with SendInput, and only while that window is in front; otherwise the run stops.
Result per run: modules.json (path, SHA-256 and origin of every loaded module), run.json (steps, times, exit code), prism3d.log, screenshots by the game itself (*.bmp -> *.png), sound level.
"""
import ctypes, hashlib, json, os, shutil, struct, subprocess, sys, time, zlib
from ctypes import wintypes as w
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
GOG, BUILT, RUN = ROOT / 'assets/gog', ROOT / 'build/standalone/game', ROOT / 'build/run'
KEEP = ['duke/sys/duke_base.dll']                  # taken from the original unless --game-dll; granny.dll is never built, so it always stays
SETTINGS = '''
# written by tools/runtest.py
uset r_device "dx8"
uset r_mode "1024x768x32"
uset r_fullscreen "0"
uset dx8_fullscreen "0"
uset gl_fullscreen "0"
bind_cmd F12 "exec rt.cfg" 1
'''
u32, k32, psapi = ctypes.WinDLL('user32', use_last_error=True), ctypes.WinDLL('kernel32', use_last_error=True), ctypes.WinDLL('psapi', use_last_error=True)
k32.OpenProcess.restype = w.HANDLE; u32.GetForegroundWindow.restype = w.HWND
psapi.EnumProcessModulesEx.argtypes = [w.HANDLE, ctypes.POINTER(w.HMODULE), w.DWORD, ctypes.POINTER(w.DWORD), w.DWORD]; psapi.GetModuleFileNameExW.argtypes = [w.HANDLE, w.HMODULE, w.LPWSTR, w.DWORD]


def sha(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def tree(d): return {p.relative_to(d).as_posix(): sha(p) for p in sorted(Path(d).rglob('*')) if p.is_file()}


def png(b):
    """PNG of a 24-bit BMP; Python without -I packages has no image library"""
    at, x, y, bits = struct.unpack_from('<I', b, 10)[0], *struct.unpack_from('<ii', b, 18), struct.unpack_from('<H', b, 28)[0]; assert bits == 24, bits; row = (x * 3 + 3) & ~3; out = bytearray()
    for i in range(abs(y)):
        r = bytearray(b[at + (y - 1 - i if y > 0 else i) * row:][:x * 3]); r[0::3], r[2::3] = r[2::3], r[0::3]; out += b'\0' + r
    part = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    return b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', x, abs(y), 8, 2, 0, 0, 0)) + part(b'IDAT', zlib.compress(bytes(out), 6)) + part(b'IEND', b'')


def setup(game_dll=False):
    RUN.mkdir(parents=True, exist_ok=True); g = RUN / 'assets_gog.json'; now = tree(GOG)
    if g.exists() and json.loads(g.read_text()) != now: raise SystemExit('assets/gog is not what it was at the first setup')
    g.write_text(json.dumps(now, indent=1)); built = {p.relative_to(BUILT).as_posix() for p in BUILT.rglob('*') if p.is_file()}
    for d in ('orig', 'ours'):
        t = RUN / d
        if t.exists(): shutil.rmtree(t)
        shutil.copytree(GOG, t)
        for p in t.rglob('*'): p.chmod(0o666)
        (t / 'DukeNukemMP.exe').unlink()          # the launcher is not needed and would use the registry
        c = t / 'duke/base/config.cfg'; c.write_text(c.read_text() + SETTINGS); (t / 'duke/base/rt.cfg').write_text('')
    took = [b for b in sorted(built) if game_dll or b not in KEEP]
    for b in took:
        if not (GOG / b).exists(): raise SystemExit(f'{b} is not in the installation')
        shutil.copyfile(BUILT / b, RUN / 'ours' / b)
    print('ours:', len(took), 'files of the build,', 'our game DLL' if game_dll else 'the original game DLL')


def guard():
    ok = json.loads((RUN / 'assets_gog.json').read_text()) == tree(GOG); print('assets/gog unchanged' if ok else 'assets/gog CHANGED'); return 0 if ok else 1


# ---- input

class KI(ctypes.Structure): _fields_ = [('wVk', w.WORD), ('wScan', w.WORD), ('dwFlags', w.DWORD), ('time', w.DWORD), ('extra', ctypes.c_size_t)]
class MI(ctypes.Structure): _fields_ = [('dx', w.LONG), ('dy', w.LONG), ('data', w.DWORD), ('dwFlags', w.DWORD), ('time', w.DWORD), ('extra', ctypes.c_size_t)]
class U(ctypes.Union): _fields_ = [('ki', KI), ('mi', MI)]
class INPUT(ctypes.Structure): _fields_ = [('type', w.DWORD), ('u', U)]
SCAN = {'esc': 1, 'enter': 28, 'space': 57, 'lctrl': 29, 'lalt': 56, 'z': 44, 'x': 45, 'f1': 59, 'f5': 63, 'f9': 67, 'f11': 87, 'f12': 88, 'up': 0x148, 'down': 0x150, 'left': 0x14b, 'right': 0x14d, 'tab': 15,
        **{str(i): i + 1 for i in range(1, 10)}}


class Game:
    def __init__(s, which, name, args=(), limit=240):
        s.dir, s.out = RUN / which, RUN / 'out' / f'{which}-{name}'; s.which, s.name, s.limit = which, name, limit; shutil.rmtree(s.out, ignore_errors=True); s.out.mkdir(parents=True)
        for f in ('prism3d.log', 'prism3d.crash'): (s.dir / f).unlink(missing_ok=True)
        s.steps, s.held, s.shots, s.peak = [], set(), [], 0.0; (s.dir / 'duke/base/rt.cfg').write_text('')
        s.t0 = time.time(); s.p = subprocess.Popen([str(s.dir / 'prism3d.exe'), *args], cwd=s.dir, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL); s.note('start', pid=s.p.pid)
    def note(s, what, **k): s.steps.append({'t': round(time.time() - s.t0, 2), 'step': what, **k}); print(f"  {s.steps[-1]['t']:7.2f} {what}", *(f'{a}={b}' for a, b in k.items()), flush=True)
    def alive(s): return s.p.poll() is None
    def check(s):
        if not s.alive(): raise RuntimeError(f'the game ended by itself, exit code {s.p.returncode:#x}')
        if time.time() - s.t0 > s.limit: raise RuntimeError('time limit')
    def wait(s, sec):
        e = time.time() + sec
        while time.time() < e: s.check(); time.sleep(min(0.05, max(0, e - time.time())))
    def log(s):
        try: return (s.dir / 'prism3d.log').read_text(encoding='latin1')
        except OSError: return ''
    def until(s, text, sec=60, after=0):
        """wait until the log of the game has the text behind position `after`"""
        e = time.time() + sec
        while text not in s.log()[after:]:
            s.check(); time.sleep(0.1)
            if time.time() > e: raise RuntimeError(f'not in the log after {sec} s: {text}')
        s.note(f'log: {text}')
    def window(s):
        found = []
        def one(h, _):
            pid = w.DWORD(); u32.GetWindowThreadProcessId(h, ctypes.byref(pid))
            if pid.value == s.p.pid and u32.IsWindowVisible(h): r = w.RECT(); u32.GetClientRect(h, ctypes.byref(r)); found.append((r.right * r.bottom, h, r.right, r.bottom))
            return True
        u32.EnumWindows(ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)(one), 0); return max(found, default=None)
    def front(s):
        """the window of the game, in front; keys go nowhere else"""
        s.check(); q = s.window()
        if not q: raise RuntimeError('no window')
        if u32.GetForegroundWindow() != q[1]:
            u32.SetForegroundWindow(q[1]); time.sleep(0.3)
            if u32.GetForegroundWindow() != q[1]: raise RuntimeError('the window of the game is not in front')
        return q
    def send(s, key, up):
        c = SCAN[key]; i = INPUT(1, U(ki=KI(0, c & 0xff, 8 | (1 if c & 0x100 else 0) | (2 if up else 0), 0, 0))); u32.SendInput(1, ctypes.byref(i), ctypes.sizeof(i)); (s.held.discard if up else s.held.add)(key)
    def key(s, key, hold=0.12): s.front(); s.send(key, False); s.wait(hold); s.send(key, True); s.wait(0.05)
    def keys(s, keys, hold):
        s.front()
        for k in keys: s.send(k, False)
        s.wait(hold)
        for k in keys: s.send(k, True)
    def command(s, *lines):
        """commands of the game's console"""
        (s.dir / 'duke/base/rt.cfg').write_text('\n'.join(lines) + '\n'); n = len(s.log()); s.key('f12')
        e = time.time() + 10
        while 'executing rt.cfg' not in s.log()[n:]:
            s.check(); time.sleep(0.05)
            if time.time() > e: raise RuntimeError(f'the game did not take the command: {lines}')
        s.note('command', text='; '.join(lines)); return n
    def sound(s, sec):
        """highest level the game sends to the output device during `sec` seconds"""
        from runtest_sound import Meter
        m, e, top, seen = Meter(), time.time() + sec, 0.0, False
        while time.time() < e:
            s.check(); v = m.peak(s.p.pid); seen |= v is not None; top = max(top, v or 0.0); time.sleep(0.05)
        s.note('sound', session=seen, peak=round(top, 4)); return top
    def shot(s, name):
        s.command(f'screenshot 1024 768 "rt_{name}.bmp"'); f = s.dir / f'duke/base/rt_{name}.bmp'; e = time.time() + 8
        while not f.exists() or f.stat().st_size < 1000:
            s.check(); time.sleep(0.05)
            if time.time() > e: s.note('no screenshot', name=name); return
        time.sleep(0.3); s.shots.append(name); (s.out / f'{name}.png').write_bytes(png(f.read_bytes())); f.unlink()
    def modules(s):
        h = k32.OpenProcess(0x410, False, s.p.pid); a = (w.HMODULE * 1024)(); n = w.DWORD(); psapi.EnumProcessModulesEx(h, a, ctypes.sizeof(a), ctypes.byref(n), 3); out = {}; b = ctypes.create_unicode_buffer(1024)
        for m in a[:n.value // ctypes.sizeof(w.HMODULE)]:
            psapi.GetModuleFileNameExW(h, m, b, 1024); p = Path(b.value)
            if s.dir in p.parents:
                r = p.relative_to(s.dir).as_posix(); x = sha(p); g, o = GOG / r, BUILT / r
                out[r] = {'sha256': x, 'origin': '+'.join([k for k, q in (('original', g), ('built', o)) if q.exists() and sha(q) == x]) or 'UNKNOWN', 'base': hex(m)}
            else: out[str(p)] = {'origin': 'system'}
        k32.CloseHandle(h); (s.out / 'modules.json').write_text(json.dumps(out, indent=1)); own = {k: v['origin'] for k, v in out.items() if v['origin'] != 'system'}; s.note('modules', **{k.split('/')[-1].split('.')[0]: v for k, v in own.items()}); return out
    def finish(s, error=''):
        for k in list(s.held): s.send(k, True)
        killed = s.alive()
        if killed: s.p.kill(); s.p.wait()
        for f in ('prism3d.log', 'prism3d.crash'):
            if (s.dir / f).exists(): shutil.copyfile(s.dir / f, s.out / f)
        s.note('end', code=hex(s.p.returncode & 0xffffffff), killed=killed, crash=(s.out / 'prism3d.crash').exists(), error=error)
        (s.out / 'run.json').write_text(json.dumps({'which': s.which, 'scenario': s.name, 'steps': s.steps, 'shots': s.shots, 'code': s.p.returncode, 'killed': killed, 'error': error}, indent=1)); return not killed and not error and s.p.returncode == 0


def run(which, scenario):
    import runtest_scenarios as R
    f = R.S[scenario]; getattr(f, 'before', lambda *_: None)(RUN, which); g = Game(which, scenario, getattr(f, 'args', ()), getattr(f, 'limit', 240)); err = ''
    try: f(g)
    except Exception as e: err = f'{type(e).__name__}: {e}'
    ok = g.finish(err); print('RUN OK' if ok else 'RUN FAILED', which, scenario, err); return 0 if ok else 1


if __name__ == '__main__':
    sys.path.insert(0, str(Path(__file__).resolve().parent)); u32.SetProcessDPIAware(); a = sys.argv[1:]
    if a[:1] == ['setup']: setup('--game-dll' in a)
    elif a[:1] == ['guard']: sys.exit(guard())
    elif a[:1] == ['run'] and len(a) == 3: sys.exit(run(a[1], a[2]))
    else: raise SystemExit(__doc__)
