"""Scenarios of tools/runtest.py. Each gets the running game; an exception means failure."""
S = {}


def scenario(name, args=(), limit=240):
    def d(f): f.args, f.limit = args, limit; S[name] = f; return f
    return d


def leave(g):
    """leave by the game's own command and wait for the process to end"""
    import time
    g.command('quit'); e = time.time() + 20
    while g.alive():
        time.sleep(0.05)
        if time.time() > e: raise RuntimeError('does not end after quit')
    g.note('ended by itself')


@scenario('start', limit=60)
def start(g):
    g.until('resolution:', 40); g.wait(6); g.modules(); g.shot('start'); leave(g)


def ready(g):
    """wait for the first screen of the game"""
    g.until('resolution:', 40); g.until('scr_intro.sc read OK', 20); g.wait(2)


@scenario('menu', limit=120)
def menu(g):
    """main menu and its pages, with real keys"""
    ready(g); g.key('esc'); g.wait(3); g.shot('1_after_esc'); g.sound(3)
    for i, k in enumerate(('down', 'down', 'enter', 'down', 'esc')): g.key(k); g.wait(1.2); g.shot(f'{i + 2}_{k}')
    leave(g)


@scenario('demo', limit=150)
def demo(g):
    """a demo of the original: level, models, effects, sound"""
    ready(g); n = g.command('play demo000 1'); g.until("playing demo from", 20, n)
    for t in (5, 10, 15, 20): g.wait(5); g.shot(f't{t:02}')
    g.sound(4); leave(g)


@scenario('level', limit=200)
def level(g):
    """a new level: walk, jump, shoot with real keys; save, walk on, load; pause menu; leave"""
    ready(g); n = g.command('uset g_p_god 1', 'map e01p01_a01'); g.until("server_load('e01p01_a01'", 60, n); g.wait(10); g.shot('1_loaded'); g.modules()
    g.keys(['right'], 1.5); g.shot('2_right'); g.keys(['right', 'lctrl'], 0.8); g.shot('3_jump'); g.keys(['lalt'], 0.6); g.shot('4_shot'); g.sound(3)
    g.key('f5'); g.wait(3); g.shot('5_saved'); g.keys(['right'], 2); g.shot('6_further'); g.command('quickload 1'); g.wait(8); g.shot('7_restored'); g.key('esc'); g.wait(2); g.shot('8_escape'); leave(g)


@scenario('gl', args=('-lenv', 'r_device=gl', 'gl_fullscreen=0', 'r_fullscreen=0'), limit=120)
def gl(g):
    """the OpenGL renderer"""
    ready(g); n = g.command('uset g_p_god 1', 'map e01p01_a01'); g.until("server_load('e01p01_a01'", 60, n); g.wait(10); g.keys(['right'], 1.5); g.shot('1_right'); g.keys(['left'], 0.7); g.shot('2_left'); leave(g)


@scenario('episodes', limit=240)
def episodes(g):
    """one level of each episode; every level start runs the entity code and the open functions of duke_base"""
    ready(g); g.command('uset g_p_god 1')
    for m in ('e01p02_a02', 'e02p01_a02', 'e03p03_a01', 'e04p02_a02', 'e05p02_a02', 'e06p03_a01', 'e07p02_a01', 'e08p02_a03'):
        n = g.command(f'map {m}'); g.until(f"server_load('{m}'", 60, n); g.wait(8); g.keys(['right', 'lalt'], 1.5); g.shot(m)
    leave(g)
