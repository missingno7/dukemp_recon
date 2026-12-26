"""Plays the game: works the program line by line through its standard input and output (engine/check.cpp, talk), as fast as the computer can.
python -I port/tests/play.py [--exe EXE] [--data assets/gog] [--difficulty 0-2] [--window 1280x720] [NAME ...]        without names: the list of the checks
The player is put to a place, or is given things; what happens there then, the game does itself. Pictures and logs: build/run/play/NAME"""
import math, os, re, shutil, subprocess, sys, time, zipfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import run
ROOT, MAIN = run.ROOT, run.MAIN
KEYS = dict(left=0xcb, right=0xcd, up=0xc8, down=0xd0, jump=0x1d, attack=0x38, kick=0x39, pipebomb=0x2c, look=0x9d, zoom=0x2d, escape=0x01, enter=0x1c, back=0x0e, space=0x39, f1=0x3b, f5=0x3f, f9=0x43, f10=0x44)
FPS = 60


class Dead(Exception): pass


class Entity:
    def __init__(self, l):
        f = l.split('\t'); self.uid = f[0]; self.cls, self.name = f[1:3]; self.type = int(f[3], 16); self.user = int(f[4], 16)
        self.pos = tuple(map(float, f[5].split())); self.radius = float(f[6]); self.health = float(f[7]); self.state = int(f[8]); self.owner = f[9]
    def __repr__(self): return f'<{self.uid} {self.cls} {self.name} {self.pos} h{self.health} s{self.state}>'


class Game:
    """One run of the program. A frame lasts 1/60 s of the game"""
    def __init__(self, a, name, env={}, keep=False, window=None, fps=FPS):
        self.fps = fps; self.dir = ROOT / 'build/run/play' / name; self.notes = []; self.hanging = None; self.held = set(); self.frames = 0
        if not keep: shutil.rmtree(self.dir, ignore_errors=True)
        self.dir.mkdir(parents=True, exist_ok=True)
        e = {**os.environ, 'DUKEMP_DATA': str(a.data), 'DUKEMP_HIDDEN': '1', 'DUKEMP_WINDOW': window or a.window, 'SDL_AUDIO_DRIVER': 'dummy', 'DUKEMP_TALK': '1', 'DUKEMP_STEP': str(round(1e6 / fps)), **env}
        self.err = (self.dir / 'stderr.txt').open('w'); self.last = ''
        self.p = subprocess.Popen([str(a.exe)], cwd=self.dir, env=e, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=self.err, encoding='latin1')
    def trace(self, *what):
        with (self.dir / 'trace.txt').open('a') as f: print(self.frames, *what, file=f)
    def say(self, line):
        self.last = line
        try: self.p.stdin.write(line + '\n')
        except OSError: raise Dead(self.why())
    def ask(self, line):
        self.say(line); out = []
        try: self.p.stdin.flush()
        except OSError: raise Dead(self.why())
        while True:
            l = self.p.stdout.readline()
            if not l: raise Dead(self.why())
            if l[0] != '>': continue  # what the program prints itself
            l = l[1:].rstrip('\r\n')
            if l == '.': return out
            out.append(l)
    def why(self):
        try: code = self.p.wait(10)
        except subprocess.TimeoutExpired: code = 'hangs'
        self.err.flush(); return f'the program has ended with {code} after "{self.last}": ' + (self.dir / 'stderr.txt').read_text(errors='replace')[:600]
    def step(self, n=1): self.frames += n; self.ask(f'step {n}')
    def seconds(self, s): self.step(max(1, round(s * self.fps)))
    def events(self):
        new = [tuple(l.split('\t')) for l in self.ask('events')]; self.notes += new; return new
    def fields(self, what):
        d = {}
        for l in self.ask('?' + what): k, *v = l.split('\t'); d.setdefault(k, []).append(v[0] if len(v) == 1 else v)
        return {k: v[0] if len(v) == 1 and k not in ('loaded', 'finished') else v for k, v in d.items()}
    def game(self): return self.fields('game')
    def player(self): return self.fields('player')
    def monster(self, uid): return self.fields(f'monster {uid}')
    def list(self, cls=None):
        l = [Entity(x) for x in self.ask('?list')]; return [e for e in l if cls is None or re.fullmatch(cls, e.cls)]
    def entity(self, uid): l = self.ask(f'?entity {uid}'); return Entity(l[0]) if l else None
    def pins(self, uid): return {f[0]: int(f[2]) for f in (l.split('\t') for l in self.ask(f'?pins {uid}'))}
    def get(self, uid, name): l = self.ask(f'?get {uid} {name}'); return l[0] if l else None
    def down(self, *keys):
        for k in keys:
            if k not in self.held: self.held.add(k); self.say(f'keydown {KEYS.get(k, k)}')
    def up(self, *keys):
        for k in keys or list(self.held): self.held.discard(k); self.say(f'keyup {KEYS.get(k, k)}')
    def press(self, key, frames=4): self.down(key); self.step(frames); self.up(key); self.step(2)
    def place(self, pos, yaw=90.0): self.ask('?place %.2f %.2f %.2f %.1f' % (*pos, yaw))
    def spots(self, uid):
        """Places for the player inside an area, on one of his tracks; those with ground under his feet first: [(where, height above the ground, track)]"""
        out = []; low = high = None
        for l in self.ask(f'?area {uid}'):
            f = l.split('\t')
            if f[0] == 'area': low, high = (tuple(map(float, x.split())) for x in f[2:4]); continue
            x, y, z = map(float, f[1].split()); d = float(f[2])
            if d >= 0 and y - d + 49 >= low[1] - 48: y, d = min(y, y - d + 49), 1.0 if y - d + 49 <= high[1] else d
            if (((x, y, z), d, f[3])) not in out: out.append(((x, y, z), d, f[3]))
        mid = [(a + b) / 2 for a, b in zip(low, high)] if low else 0
        bad = [[tuple(map(float, x.split())) for x in self.ask(f'?area {e.uid}')[0].split('\t')[2:4]] for e in self.list('area_damage')]
        hurts = lambda p: any(all(a - 30 <= x <= b + 30 for a, x, b in zip(lo, p, hi)) for lo, hi in bad)
        return sorted(out, key=lambda p: (p[1] < 0, hurts(p[0]), 'auto' in p[2], sum((a - b) ** 2 for a, b in zip(p[0], mid))))
    def enter(self, uid, yaw=90.0, frames=6):
        """Brings the player into an area; what happens there is up to the game. Gives the place, or None if there is no way"""
        s = self.spots(uid)
        if not s: return None
        here, _, name = s[0]; track = self.named(name, 'game_track_auto')
        if track: self.ride(track, here)
        else: self.place(here, yaw)
        self.step(frames); return s[0]
    def ride(self, track, to):
        """Goes along a track that takes the player by itself, to its end at `to`, from the other end"""
        ends = [tuple(map(float, l.split())) for l in self.ask(f'?track {track.uid}')]; away = lambda p: abs(p[0] - to[0]) + abs(p[2] - to[2])
        a = max((ends[0], ends[-1]), key=away); f = self.ask(f'?area {track.uid}')[0].split('\t'); low, high = float(f[2].split()[1]), float(f[3].split()[1])
        s = self.near((a[0], (low + high) / 2, a[2])); self.place(s[1] if s else (a[0], (low + high) / 2, a[2]), 90); self.step(20); self.press('up', 4); self.step(4)
        here = self.game()['map']
        for i in range(120):
            p = self.player()
            if not p or p['state'] != '4' or self.game()['map'] != here: break
            self.step(10)
    def named(self, name, cls=None):
        l = [e for e in self.list(cls) if e.name == name]; return l[0] if l else None
    def shot(self, name): self.say(f'shot {name}.ppm'); self.step(2); return self.dir / f'{name}.ppm'
    def ui(self):
        """[(class, name, handler, [views])], the front one first"""
        out = []
        for l in self.ask('?ui'):
            f = l.split('\t')
            if f[0] == 'window': out.append((f[1], f[2], f[3], []))
            else: out[-1][3].append(dict(id=int(f[1]), cls=f[2], name=f[3], selected=f[4] == '1', enabled=f[5] == '1', at=tuple(map(float, f[6].split())), text=f[7]))
        return out
    def view(self, what):
        """A part of the menus by its number or a word of its text"""
        for w in self.ui():
            for v in w[3]:
                if v['id'] == what if isinstance(what, int) else v['text'] and re.search(what, v['text']): return v
        return None
    def point(self, what, press=True):
        """The mouse goes to a part of the menu, and clicks"""
        v = self.view(what)
        if not v: raise Dead(f'no {what} in {[(w[:3], [(x["id"], x["text"][-40:]) for x in w[3]]) for w in self.ui()[:3]]}')
        a, b, c, d = v['at']; self.say(f'pointer {round((a + c) / 2 * 640)} {round((b + d) / 2 * 480)}'); self.step(4)
        if press: self.say('button 0'); self.step(8)
        return v
    def type(self, text):
        for c in text: k = dict(zip('qwertyuiopasdfghjklzxcvbnm1234567890', [*range(16, 26), *range(30, 39), *range(44, 51), *range(2, 12)])).get(c.lower(), 0x39); self.say(f'keydown {k} {c}'); self.step(2); self.say(f'keyup {k}'); self.step(2)
    def shown(self): return [w[1] + ':' + w[0] for w in self.ui() if w[1] not in ('shortcuts', 'black')]
    def until(self, ready, limit=30, every=0.25):
        """Runs until ready() gives something, at most limit seconds of the game"""
        t = 0.0
        while t < limit:
            r = ready()
            if r: return r
            self.seconds(every); t += every
        return ready()
    def in_level(self, name=None):
        g = self.game(); return g if g and g['mode'] == '7' and g['entering'] == '255' and g['requests'] == '0' and (name is None or g['map'] == name) else None
    def start(self):
        """Past the logos to the menu"""
        self.step(150); self.press('escape'); self.seconds(1)
    def map(self, name, difficulty=1):
        self.say(f'map {name} {difficulty}'); self.step(10)
        if not self.until(lambda: self.in_level(name), 60): raise Dead(f'{name} does not start: {self.game()}')
    def log(self): return (self.dir / 'prism3d.log').read_text(encoding='latin1')
    def quit(self):
        self.say('quit'); self.say('step 600')
        try: self.p.stdin.close()
        except OSError: pass
        try: self.code = self.p.wait(30)
        except subprocess.TimeoutExpired: self.p.kill(); self.code = 'hangs'
        self.err.close(); return self.code
    def __enter__(self): return self
    def __exit__(self, *x):
        if self.p.poll() is None: self.p.kill()
        self.p.wait(); self.err.close()
    # what a person would do, made short: the way to a place is left out, what happens there is up to the game
    def near(self, pos, reach=200):
        """The place on a track of the player that is closest to pos"""
        best = None
        for l in self.ask('?near %.1f %.1f %.1f' % tuple(pos)):
            f = l.split('\t'); p = tuple(map(float, f[1].split())); d = float(f[2])
            if 0 <= d < 150: p = (p[0], p[1] - d + 49, p[2])
            away = sum((a - b) ** 2 for a, b in zip(p, pos)) ** 0.5
            if best is None or away < best[0]: best = (away, p, f[3], 0 <= d < 150)
        return best if best and best[0] <= reach else None
    def go_near(self, e, yaw=270.0):
        s = self.near(e.pos)
        if not s: raise Dead(f'no way to {e}')
        self.place(s[1], yaw); self.step(20); return s
    def walk(self, frames=12):
        """A few steps to one side and back: things are touched only by somebody who moves"""
        for k in ('right', 'left', 'left', 'right'): self.down(k); self.step(frames); self.up(k); self.step(4)
    def heal(self): self.say('give health 100'); self.step(1)
    def keys(self): return self.player()['keys'].split()
    def take_key(self, name):
        e = name if isinstance(name, Entity) else self.named(name, 'key')
        before = self.keys(); s = self.near(e.pos)
        if not s: raise Dead(f'no way to {e}')
        for y in (s[1][1], e.pos[1]):  # a key lies on the ground or hangs in the air
            self.place((s[1][0], y, s[1][2]), 270); self.walk(); after = self.keys()
            if after != before: break
        if before == after: raise Dead(f'key {name} was not taken: {before} {after} {self.player()} {e} {s}')
        return after
    def key_of(self, name):
        """A monster that carries a key: he is killed, and the key that he leaves is taken"""
        self.say('give weap'); before = self.keys(); e = self.named(name)
        if e.cls == 'spawner_entity':  # he jumps out only now
            e = self.until(lambda: [m for m in self.list(r'monst_\w+\d') if m.health > 0 and math.dist(m.pos, e.pos) < 700 and 'spwn' in m.name], 10)
            if not e: raise Dead(f'{name} gives no monster')
            self.seconds(2); e = e[0]
        t = self.fight(e.uid)
        if t is None: raise Dead(f'{e} does not die: {self.monster(e.uid)}')
        self.seconds(1)
        if self.keys() != before: return self.keys()  # it fell on him
        k = self.until(lambda: self.list('key'), 5)
        if not k: raise Dead(f'{e} leaves no key')
        return self.take_key(self.list('key')[0])
    def give_key(self, kind): self.say('give keys'); self.say('give bomb'); self.step(2)  # what comes from another map, when a map is tried alone
    def use(self, e, frames=40):
        """Stands at a thing and presses up"""
        self.go_near(e); self.press('up', 6); self.step(frames)
    def use_switch(self, name):
        """An area_switch: stands in it and presses up. Gives what went along the wires"""
        e = self.named(name, 'area_switch'); self.events(); s = self.enter(e.uid, frames=20)
        if not s: raise Dead(f'no way to {e}')
        self.press('up', 6); self.step(60); w = [x for x in self.events() if x[0] == 'wire' or x[1] == str(e.uid)]
        if not w: raise Dead(f'{e} does nothing: {self.pins(e.uid)} {self.player()} {s}')
        return w
    def step_in(self, name):
        """An area_switch that works by itself when somebody comes in"""
        e = self.named(name, 'area_switch'); self.events()
        if not self.enter(e.uid, frames=30): raise Dead(f'no way to {e}')
        w = [x for x in self.events() if x[0] == 'wire' and x[1] == e.uid]
        if not w: raise Dead(f'{e} does nothing: {self.pins(e.uid)} {self.player()}')
        return w
    def open_lock(self, name):
        """The lock with the key, and the force field that it holds"""
        e = self.named(name, 'key_hole'); fields = {f.uid: self.pins(f.uid) for f in self.list('force_field')}; self.events(); self.use(e, 120)
        ev = self.events(); after = {f.uid: self.pins(f.uid) for f in self.list('force_field')}
        if fields == after: raise Dead(f'lock {name} opens nothing: {ev[-8:]} {self.player()} {e}')
    def babe(self, name='babe'):
        e = self.named(name, 'babe'); self.events(); self.use(e, 200); ev = self.events()
        w = [x for x in ev if x[0] == 'wire']
        if not w: raise Dead(f'{e} does not answer: {ev[-8:]} {self.player()}')
        return w
    def change(self, name, to, why=''):
        """Through a map_change to the map `to`"""
        self.heal(); here = self.game()['map']; e = self.named(name, 'map_change')
        if not e or not self.enter(e.uid): raise Dead(f'{here}: no way to {name}')
        self.until(lambda: self.game()['map'] != here or self.game()['requests'] != '0', 2)
        if self.game()['map'] == here and self.game()['requests'] == '0':  # a lift or the like would have to bring him there
            self.place(self.spots(e.uid)[0][0]); self.step(4)
        return self.arrive(here, to)
    def arrive(self, here, to, limit=30):
        g = self.until(lambda: (lambda x: x if x and x['map'] != here else None)(self.in_level()), limit)
        if not g or g['map'] != to: raise Dead(f'{here}: instead of {to}: {self.game()}')
        self.until(lambda: self.player().get('busy') == '1', 5); p = self.player()
        if not p: raise Dead(f'{to}: no player')
        return g
    def face(self, pos):
        x, _, z = map(float, self.player()['pos'].split()); return math.degrees(math.atan2(x - pos[0], pos[2] - z)) % 360
    def face_from(self, own, pos): return math.degrees(math.atan2(own[0] - pos[0], pos[2] - own[2])) % 360
    def beside(self, pos, away):
        """Places on a track, about `away` from pos and at its height"""
        out = []
        for dx, dz in ((away, 0), (-away, 0), (0, away), (0, -away)):
            s = self.near((pos[0] + dx, pos[1], pos[2] + dz), away)
            if s:
                p = s[1]; d = math.hypot(p[0] - pos[0], p[2] - pos[2])
                if d > away * 0.5 and abs(p[1] - pos[1]) < 100: out.append((s[0], p))
        return [p for _, p in sorted(out)]
    def fight(self, uid, weapon=2, away=130, limit=120, heal=True, key='attack'):
        """The player shoots at a monster until it is dead: he stands beside it, turned to it, and holds the key. Gives the seconds it took, or None"""
        t = 0.0; n = 0; self.say('give weap'); self.step(2); self.say(f'weap {weapon}'); self.step(40)
        while t < limit:
            e = self.entity(uid)
            if e is None or e.health <= 0 and e.health != -1: self.up(); return t
            if heal: self.say('give health 100')
            self.say('give ammo'); s = self.beside(e.pos, away)
            if s:
                p = s[n % len(s)]; self.place(p, math.degrees(math.atan2(p[0] - e.pos[0], e.pos[2] - p[2])) % 360); self.step(1)
            n += 1; self.down(key); self.seconds(0.75); self.up(key); self.step(5); t += 0.75 + 5 / self.fps
        self.up(); return None
    def boss(self):
        """The fight of the boss of this map, from its beginning to the end. Gives what is worth a line in the report"""
        m = self.game()['map']; return BOSSES[m](self)
    def boss_on_foot(self, name, switches, weapon=3, away=130):
        for w in switches: self.enter(self.named(w, 'area_switch').uid, frames=20); self.film()
        e = self.named(name); full = e.health
        if not self.until(lambda: self.entity(e.uid).state not in (0, 9), 60): raise Dead(f'{e} does not wake up: {self.monster(e.uid)}')
        self.film(); self.events(); self.place(self.beside(self.entity(e.uid).pos, away)[0]); hurt = 0
        self.seconds(8); hurt = sum(float(x[4]) - float(x[5]) for x in self.events() if x[0] == 'health' and x[2] == 'actor_player' and float(x[5]) < float(x[4]))
        if self.player()['health'] == '0': self.until(lambda: self.player().get('health') not in (None, '0'), 20); self.film()
        t = self.fight(e.uid, weapon, away, limit=200)
        if t is None: raise Dead(f'{name} does not die: {self.entity(e.uid)} {self.monster(e.uid)}')
        self.seconds(12); self.film(); left = [x for x in self.events()]; self.notes += left
        return f'health {full}, hurts the player by {hurt:.0f} in 8 s, dead after {t:.0f} s'
    def boss_wozma(self, limit=2000):
        """The hidden one: he hangs over his cube and does nothing until he is hit; beaten, he sends the player back to Mech Nukem"""
        e = self.named('boss_wozma1'); full = e.health; self.say('give weap'); self.events(); self.seconds(6); seen = []; t0 = self.frames
        if self.entity(e.uid).health != full: raise Dead('he fights before he is hit')
        self.say('weap 5'); self.step(40); hurt = []; sky = set(); n = 0
        while self.frames - t0 < limit * self.fps:
            x = self.entity(e.uid); p = self.player()
            if self.game()['map'] != 'e08p03_a04': raise Dead(f'{seen}: thrown out of the fight: {self.game()}')
            if p.get('health') == '0': raise Dead(f'the player died: {seen[-5:]}')
            for v in self.events():
                if v[0] == 'health' and v[2] == 'actor_player' and float(v[5]) < float(v[4]): hurt.append(float(v[4]) - float(v[5]))
                if v[0] == 'wire' and v[2].startswith('sky_link'): sky.add(v[2])
            if x.health <= 0: break
            h = round(x.health)
            if not seen or seen[-1] != h: seen.append(h)
            self.say('give health 100'); self.say('give ammo')
            if n % 10 == 0: self.say('give weap'); self.say('give berserk')
            n += 1; self.place((x.pos[0] - 254, -32, x.pos[2]), 270.0); self.down('attack'); self.step(100); self.up(); self.step(3)
        else: raise Dead(f'he does not die: {seen}')
        self.up(); self.shot('wozma_dead'); t = (self.frames - t0) / self.fps
        if not self.until(lambda: self.in_level('e08p03_a02'), 40): raise Dead(f'no way back: {self.game()}')
        return f'health {full}, {t:.0f} s, hurts the player {len(hurt)} times by {sorted(set(map(round, hurt)))}, skies {sorted(sky)}, back in e08p03_a02 at {self.player()["pos"]}'
    def wozma(self):
        """The last part once more, after all nukes of the hardest game: the next nuke opens another way in it (actor_player_e::sub_79b90; the results of a part count when it has ended)"""
        self.film(); t = self.named('auto_track1', 'game_track_auto')
        if not self.until(lambda: self.pins(t.uid).get('area_active'), 5): raise Dead('the way to the hidden one is closed')
        w = self.named('wozma', 'map_change'); self.ride(t, self.spots(w.uid)[0][0]); self.arrive('e08p03_a02', 'e08p03_a04'); return self.boss_wozma()
    def boss_mechnukem(self, limit=900, weapon=2):
        """His head on its wires, then flying, then on the walking torso: the player stands on the platform that is nearest to being under it and shoots up"""
        self.film(); self.say('give weap'); self.enter(self.named('swi_phase1', 'area_switch').uid, frames=20); self.film(); self.say(f'weap {weapon}'); self.step(40)
        e = self.named('boss_mechnukem_head'); mark = quiet = 0; t0 = self.frames; seen = []; turn = 0
        while self.frames - t0 < limit * self.fps:
            e = self.entity(e.uid); p = self.player(); g = self.game()
            if not e: raise Dead(f'the fight was cut off: {seen[-9:]}')
            if e.health <= 0: self.up(); return seen
            state = (p.get('state'), g['letterbox'], e.state, round(e.health))
            if not seen or seen[-1][1:] != state: seen.append(((self.frames - t0) // self.fps,) + state); self.trace(seen[-1], p.get('pos'), p.get('track'), e.pos, p.get('health'))
            if turn % 5 == 0: self.say('give health 100'); self.say('give ammo')
            turn += 1
            if p.get('state') != '3' or g['letterbox'] != '0': self.up(); self.step(12); continue
            if float(p['pos'].split()[2]) > -5000: return self.mechnukem_torso(e, seen, t0, limit)
            if turn % 8 == 1:
                ground = [s for s in (self.near((e.pos[0] + dx, y, -7296), 40) for dx in range(-250, 251, 50) for y in (-4400, -4350)) if s and s[3]]
                if ground: s = min(ground, key=lambda s: abs(s[1][0] - e.pos[0])); self.place(s[1], 270.0 if s[1][0] < e.pos[0] else 90.0)
            # Every hit puts the moment off when the wires break (vf_102 sets break_time again): he stops shooting now and then
            if self.frames - quiet > 200 and e.health == mark or e.state == 2:
                self.up(); self.place((592, -4430, -7296), 270.0); self.step(200); quiet = self.frames; continue
            if e.health != mark: mark, quiet = e.health, self.frames
            self.down('up', 'attack'); self.step(12)
        self.up(); raise Dead(f'the head does not die: {seen[-20:]} {e} {self.player()}')
    def mechnukem_torso(self, e, seen, t0, limit):
        """The last part: three platforms in front of the torso, one of them after the other sinks when he strikes"""
        last = None
        while self.frames - t0 < limit * self.fps:
            e = self.entity(e.uid); p = self.player(); g = self.game()
            if not e: raise Dead(f'the fight was cut off: {seen[-9:]}')
            state = (p.get('state'), g['letterbox'], e.state, round(e.health))
            if seen[-1][1:] != state: seen.append(((self.frames - t0) // self.fps,) + state); self.trace(seen[-1], p.get('pos'), p.get('yaw'), e.pos, p.get('health'), *self.held)
            if e.health <= 0: self.up(); return seen
            self.up(); self.say('give health 100'); self.say('give ammo'); self.step(4)
            if p.get('state') != '3' or g['letterbox'] != '0': self.step(12); continue
            pads = sorted(((m.pos[2], m.pos[1]) for m in self.list('mover_elect') if m.pos[0] < 0), reverse=True)
            z, y = pads[0]; self.place((-7488, y + 49, z), 0.0); self.step(2)  # the one in front, which goes up as far as his chin
            self.down('attack') if y > -950 else self.down('up', 'attack'); self.step(40)
        self.up(); raise Dead(f'the head does not die: {seen[-20:]} {e} {self.player()}')
    def boss_queenroach(self, limit=400, weapon=2):
        """In front of her nest first, then on the roof of the train, which loses a car whenever she has lost enough health"""
        self.film(); self.say('give weap'); self.step(20); self.say(f'weap {weapon}'); self.step(40); e = self.named('boss_queenroach'); car = stand = 1e6; t0 = self.frames; seen = []; turn = 0
        while self.frames - t0 < limit * self.fps:
            e = self.entity(e.uid); p = self.player(); g = self.game()
            if not e: raise Dead(f'the fight was cut off: {seen[-9:]}')
            if e.health <= 0: self.up(); return seen
            state = (p.get('state'), g['letterbox'], e.state, round(e.health))
            if not seen or seen[-1][1:] != state: seen.append(((self.frames - t0) // self.fps,) + state); self.trace(seen[-1], p.get('pos'), p.get('yaw'), p.get('track'), e.pos, p.get('health'))
            if turn % 5 == 0: self.say('give health 100'); self.say('give ammo')
            turn += 1
            if p.get('state') == '3' and g['letterbox'] == '0':
                x, _, z = map(float, p['pos'].split()); wanted = self.face(e.pos); have = float(p['yaw']) % 360
                if abs((wanted - have + 180) % 360 - 180) > 100: self.place((x, float(p['pos'].split()[1]), z), wanted)
                if e.state == 1 and turn % 20 == 1: self.place((16200, -79, -112), 270.0)
                if e.state == 2 and (turn % 20 == 1 or abs(e.pos[2] + 112) > 5):
                    if abs(e.pos[2] + 112) > 5: car = min(car, stand - 816)  # she leaps to the next car: so does he
                    else: car = stand = e.pos[0]
                    roof = [s for s in (self.near((car - away, 208, -112), 60) for away in (450, 500, 400, 550, 600, 350)) if s and s[3] and s[1][1] > 180]
                    if roof: self.place(roof[0][1], 270.0)
                self.down('up', 'attack') if e.state == 1 else (self.up('up') if 'up' in self.held else None, self.down('attack'))
            self.step(12)
        self.up(); raise Dead(f'the queen does not die: {seen[-20:]} {e} {self.player()}')
    def boss_porkchopper(self, limit=600):
        """Shoots the wing off, kills the pigs that jump from the helicopter, then follows it on its rope and shoots the engine"""
        self.say('give weap'); self.say('give ammo'); self.film(); self.step(40); self.say('weap 2'); self.step(40); t0 = self.frames; seen = []; turn = 0
        while self.frames - t0 < limit * self.fps:
            l = self.list(); at = {e.name: e for e in l if 'porkchopper' in e.name}; p = self.player(); chopper = at.get('boss_porkchopper'); g = self.game()
            if not chopper or chopper.health <= 0: self.up(); return seen
            state = (p.get('state'), g['letterbox'], round(chopper.health), len([e for e in l if e.cls.startswith('monst_pig')]))
            if not seen or seen[-1][1:] != state: seen.append(((self.frames - t0) // self.fps,) + state); self.trace(seen[-1], *self.held)
            if turn % 10 == 0: self.say('give health 100'); self.say('give ammo')
            turn += 1; pigs = [e for e in l if e.cls.startswith('monst_') and e.health > 0]
            if p.get('state') == '13' and g['letterbox'] == '0':  # hangs on the rope ladder: one way of aiming after the other
                way = LADDER[turn // 6 % len(LADDER)]
                if turn % 6 == 0: self.up(); self.down(*way)
                aim = at['porkchopper_engine'].pos; me = tuple(map(float, p['pos'].split()))
                if self.hanging != chopper.health: self.trace('hit', chopper.health, way, [round(a - b) for a, b in zip(aim, me)], p['rotation']); self.hanging = chopper.health
                self.step(12); continue
            if p.get('state') != '3' or g['letterbox'] != '0': self.up(); self.step(6); continue
            pigs = [e for e in pigs if abs(e.pos[1] + 2090) < 80]
            if pigs:
                self.up(); self.fight(pigs[0].uid, 2, 90, limit=8)
                continue
            aim = at.get('porkchopper_wing' if chopper.health > 150 else 'porkchopper_vulcan'); x = max(1020, min(2820, aim.pos[0])) if aim else 2000; s = self.near((x, -2064, 384 - x), 300)  # the roof ends there
            if s: self.place(s[1], float(p['yaw']))
            self.down('up', 'attack'); self.step(3)
        self.up(); raise Dead(f'the helicopter does not come down: {seen[-20:]} {chopper} {self.player()}')
    def film(self, limit=90):
        """Waits while the game itself holds the player or the camera (a scene)"""
        self.until(lambda: self.game()['letterbox'] == '0' and self.game()['skip'] == '0' and self.player().get('health') != '0', limit)
    def finish(self, switch, to):
        """The real end of a part: the switch of the end, the statistics, a key, the next map"""
        self.heal(); here = self.game()['map']; e = self.named(switch, 'area_switch')
        if not self.enter(e.uid): raise Dead(f'{here}: no way to {switch}')
        self.statistics(here); self.arrive(here, to)
    def intro(self, to):
        """The story, a key, the film with the television, the first level"""
        self.seconds(2); self.shot('story'); self.press('enter'); self.seconds(12); self.shot('film'); return self.arrive('e01_intro', to, 150)
    def won(self, to):
        """The boss is dead: his last scene, the statistics of the episode, the next map"""
        here = self.game()['map']; self.statistics(here, 90); return self.arrive(here, to)
    def credits(self, limit=600):
        """The closing credits roll to their end, then the menu is there again"""
        t0 = self.frames
        if not self.until(lambda: self.ask('?ui') and [w for w in self.ui() if 'credit' in w[0] + w[1]], 60): raise Dead(f'no credits: {self.game()} {self.ui()}')
        t1 = self.frames; self.seconds(20); self.shot('credits')
        g = self.until(lambda: self.game()['mode'] in ('6', '8') and self.game(), limit)
        if g and g['mode'] == '8':  # a game that was begun with NEW GAME asks for its name before it ends
            self.seconds(1); self.shot('save_dialog'); self.press('enter'); g = self.until(lambda: self.game()['mode'] == '6' and self.game(), 20)
        if not g: self.shot('credits_end'); raise Dead(f'the credits do not end: {self.game()} {self.ui()}')
        self.seconds(3); self.shot('menu_again'); return f'credits after {(t1 - t0) / self.fps:.0f} s, menu after {(self.frames - t1) / self.fps:.0f} s more'
    def statistics(self, here, limit=40):
        w = self.until(lambda: [w for w in self.ui() if w[1] == 'partend'], limit)
        if not w: raise Dead(f'{here}: no statistics: {self.game()} {self.ui()}')
        self.seconds(9); self.stats = self.shot(here + '_stats')
        t = 0
        while [w for w in self.ui() if w[1] == 'partend']:
            self.press('enter'); self.seconds(1); t += 1
            if t > 40: raise Dead(f'{here}: the statistics do not end {self.ui()}')


LADDER = [('down',), ('down',), ('left', 'attack'), ('left', 'attack'), ('up',), ('left', 'attack'), ('left', 'attack'), ('up',), ('left', 'attack'), ('left', 'attack'), ('up',), ('left', 'attack')]
BOSSES = {
 'e08p03_a04': lambda g: g.boss_wozma(),
 'e08p03_a02': lambda g: g.boss_mechnukem(),
 'e04p03_a02': lambda g: g.boss_queenroach(),
 'e01p03_a02': lambda g: g.boss_porkchopper(),
 'e02p03_a02': lambda g: g.boss_on_foot('monst_gatoroidb1', []),
 'e03p03_a03_r01': lambda g: g.boss_on_foot('monst_roachoidb1', []),
 'e05p03_a02': lambda g: g.boss_on_foot('monst_ratoidb1', ['area_switch1']),
 'e06p03_a02': lambda g: g.boss_on_foot('monst_gloppoidb1', ['area_switch2']),
 'e07p03_a02': lambda g: g.boss_on_foot('monst_femechb1', ['area_switch3']),
}
CAMPAIGN = [  # map, what has to be done in it, the way out. Straight from the wires of the maps (world.scr)
 ('e01_intro', [], ('intro', 'e01p01_a01')),
 ('e01p01_a01', [], ('change', 'end', 'e01p01_a02')),
 ('e01p01_a02', [('use_switch', 'area_switch4')], ('change', 'room', 'e01p01_a02_r01')),
 ('e01p01_a02_r01', [('take_key', 'yellow_key2')], ('change', 'room', 'e01p01_a02')),
 ('e01p01_a02', [('babe',), ('open_lock', 'key_hole3')], ('finish', 'area_switch5', 'e01p02_a01')),
 ('e01p02_a01', [], ('change', 'end', 'e01p02_a02')),
 ('e01p02_a02', [('babe',), ('key_of', 'monst_pigoid22'), ('open_lock', 'key_hole4')], ('finish', 'area_switch1', 'e01p03_a01')),
 ('e01p03_a01', [('babe',)], ('change', 'room', 'e01p03_a01_r01')),
 ('e01p03_a01_r01', [('take_key', 'key1')], ('change', 'start', 'e01p03_a01')),
 ('e01p03_a01', [('open_lock', 'key_hole4')], ('change', 'end', 'e01p03_a02')),
 ('e01p03_a02', [('boss',)], ('won', 'e02p01_a01')),
 ('e02p01_a01', [], ('change', 'end', 'e02p01_a02')),
 ('e02p01_a02', [('babe',), ('key_of', 'monst_pigoid25'), ('open_lock', 'key_hole4')], ('change', 'end', 'e02p01_a03')),
 ('e02p01_a03', [], ('finish', 'area_switch1', 'e02p02_a01')),
 ('e02p02_a01', [], ('change', 'end', 'e02p02_a02')),
 ('e02p02_a02', [('babe',)], ('change', 'end', 'e02p02_a03')),
 ('e02p02_a03', [], ('change', 'end', 'e02p02_a03_r01')),
 ('e02p02_a03_r01', [('step_in', 'area_switch7'), ('key_of', 'spawner_entity2')], ('change', 'vent_exit', 'e02p02_a03')),
 ('e02p02_a03', [('open_lock', 'key_hole4')], ('finish', 'area_switch1', 'e02p03_a01')),
 ('e02p03_a01', [('babe',)], ('change', 'goodies', 'e02p03_a01_r01')),
 ('e02p03_a01_r01', [('take_key', 'red_key'), ('open_lock', 'key_hole4')], ('change', 'end', 'e02p03_a02')),
 ('e02p03_a02', [('boss',)], ('finish', 'area_switch_end', 'e03p01_a01')),
 ('e03p01_a01', [], ('change', 'end', 'e03p01_a02')),
 ('e03p01_a02', [], ('change', 'end', 'e03p01_a03')),
 ('e03p01_a03', [], ('change', 'room', 'e03p01_a03_r01')),
 ('e03p01_a03_r01', [('take_key', 'yellow_key2'), ('babe',)], ('change', 'room', 'e03p01_a03')),
 ('e03p01_a03', [('open_lock', 'key_hole4')], ('finish', 'area_switch2', 'e03p02_a01')),
 ('e03p02_a01', [], ('change', 'end', 'e03p02_a02')),
 ('e03p02_a02', [('babe',)], ('change', 'room', 'e03p02_a02_r01')),
 ('e03p02_a02_r01', [('take_key', 'key2')], ('change', 'room', 'e03p02_a02')),
 ('e03p02_a02', [('open_lock', 'key_hole4')], ('finish', 'area_switch9', 'e03p03_a01')),
 ('e03p03_a01', [], ('change', 'end', 'e03p03_a02')),
 ('e03p03_a02', [('babe',), ('take_key', 'red_key2')], ('change', 'room', 'e03p03_a02_r01')),
 ('e03p03_a02_r01', [('open_lock', 'key_hole4')], ('change', 'end', 'e03p03_a03')),
 ('e03p03_a03', [], ('change', 'end', 'e03p03_a03_r01')),
 ('e03p03_a03_r01', [('boss',)], ('finish', 'area_switch1', 'e04p01_a01')),
 ('e04p01_a01', [], ('change', 'end', 'e04p01_a02')),
 ('e04p01_a02', [], ('change', 'end', 'e04p01_a03')),
 ('e04p01_a03', [('babe',), ('take_key', 'yellow_key2'), ('open_lock', 'key_hole4')], ('finish', 'area_switch1', 'e04p02_a01')),
 ('e04p02_a01', [], ('change', 'end', 'e04p02_a01_r01')),
 ('e04p02_a01_r01', [], ('change', 'room2', 'e04p02_a02')),
 ('e04p02_a02', [('babe',)], ('change', 'end', 'e04p02_a03')),
 ('e04p02_a03', [('take_key', 'key1'), ('open_lock', 'key_hole4')], ('change', 'end', 'e04p02_a03_r01')),
 ('e04p02_a03_r01', [], ('finish', 'area_switch1', 'e04p03_a01')),
 ('e04p03_a01', [('babe',), ('key_of', 'monst_roachoid31'), ('open_lock', 'key_hole3')], ('change', 'end', 'e04p03_a02')),
 ('e04p03_a02', [('boss',)], ('won', 'e05p01_a01')),
 ('e05p01_a01', [], ('change', 'end', 'e05p01_a01_r01')),
 ('e05p01_a01_r01', [], ('change', 'end', 'e05p01_a02')),
 ('e05p01_a02', [('take_key', 'yellow_key2')], ('change', 'room', 'e05p01_a02_r01')),
 ('e05p01_a02_r01', [('babe',)], ('change', 'room2', 'e05p01_a02')),
 ('e05p01_a02', [('open_lock', 'key_hole4')], ('finish', 'area_switch10', 'e05p02_a01')),
 ('e05p02_a01', [], ('change', 'end', 'e05p02_a02')),
 ('e05p02_a02', [('babe',), ('take_key', 'key_blue'), ('open_lock', 'key_hole4')], ('finish', 'area_switch10', 'e05p03_a01')),
 ('e05p03_a01', [('babe',), ('key_of', 'monst_securitymech21'), ('open_lock', 'key_hole4')], ('change', 'end', 'e05p03_a02')),
 ('e05p03_a02', [('boss',)], ('finish', 'area_switch4', 'e06p01_a01')),
 ('e06p01_a01', [], ('change', 'end', 'e06p01_a02')),
 ('e06p01_a02', [], ('change', 'end', 'e06p01_a03')),
 ('e06p01_a03', [('babe',)], ('change', 'end', 'e06p01_a04')),
 ('e06p01_a04', [('take_key', 'yellow_key2')], ('change', 'start', 'e06p01_a03')),
 ('e06p01_a03', [('open_lock', 'key_hole4')], ('finish', 'area_switch2', 'e06p02_a01')),
 ('e06p02_a01', [('use_switch', 'area_switch3'), ('seconds', 5)], ('change', 'end', 'e06p02_a02')),
 ('e06p02_a02', [('babe',), ('take_key', 'blue_key2')], ('change', 'end', 'e06p02_a02_r01')),
 ('e06p02_a02_r01', [('open_lock', 'key_hole4')], ('finish', 'area_switch1', 'e06p03_a01')),
 ('e06p03_a01', [('babe',), ('take_key', 'key1'), ('open_lock', 'key_hole4')], ('change', 'end', 'e06p03_a02')),
 ('e06p03_a02', [('boss',)], ('finish', 'area_switch3', 'e07p01_a01')),
 ('e07p01_a01', [], ('change', 'end', 'e07p01_a02')),
 ('e07p01_a02', [], ('change', 'end', 'e07p01_a03')),
 ('e07p01_a03', [('babe',), ('key_of', 'monst_femech21'), ('open_lock', 'key_hole4')], ('finish', 'area_switch1', 'e07p02_a01')),
 ('e07p02_a01', [('babe',), ('take_key', 'blue_key2'), ('open_lock', 'key_hole4')], ('finish', 'area_switch6', 'e07p03_a01')),
 ('e07p03_a01', [('babe',), ('take_key', 'red_key2'), ('open_lock', 'key_hole4')], ('change', 'end', 'e07p03_a02')),
 ('e07p03_a02', [('boss',)], ('finish', 'area_switch5', 'e08p01_a01')),
 ('e08p01_a01', [('use_switch', 'area_switch3'), ('seconds', 5)], ('change', 'end', 'e08p01_a02')),
 ('e08p01_a02', [('babe',), ('take_key', 'yellow_key2'), ('open_lock', 'key_hole4')], ('finish', 'area_switch1', 'e08p02_a01')),
 ('e08p02_a01', [('babe',)], ('change', 'lab5_change', 'e08p02_a06')),
 ('e08p02_a06', [('use_switch', 'area_switch1'), ('step_in', 'area_switch2'), ('key_of', 'blue_key_bitch')], ('change', 'lab5_start', 'e08p02_a01')),
 ('e08p02_a01', [('open_lock', 'key_hole4')], ('change', 'end', 'e08p02_a01_r01')),
 ('e08p02_a01_r01', [], ('finish', 'area_switch4', 'e08p03_a01')),
 ('e08p03_a01', [('babe',), ('take_key', 'key1'), ('open_lock', 'key_hole4')], ('change', 'end', 'e08p03_a02')),
 ('e08p03_a02', [('boss',)], ('won', 'e08p03_a03')),
 ('e08p03_a03', [], ('credits',)),
]


def campaign(a, name='campaign', difficulty=1, only='.*', new=True, shots=True, nukes=False, then=None):
    """The whole game in one run, from NEW GAME to the closing credits: [(map, step, what came of it)]. The player is put to the places; whatever happens there the game does itself"""
    out = []; todo = [c for c in CAMPAIGN if re.match(only, c[0])]
    with Game(a, name) as g:
        g.start()
        if new:
            g.say(f'new {difficulty}'); g.step(10)
            if not g.until(lambda: g.game()['map'] == todo[0][0] and g.game()['mode'] == '7', 60): raise Dead(f'no new game: {g.game()}')
        else: g.map(todo[0][0], difficulty)
        parts = set()
        for here, steps, way in todo:
            if g.game()['map'] != here: raise Dead(f'{here} expected: {g.game()}')
            if nukes and re.match(r'e\d\dp\d\d', here) and here[:6] not in parts: parts.add(here[:6]); g.film(); g.say('give nuke 10'); g.step(5)  # all that a part can have
            for s in steps + [way]:
                t = g.frames
                try: r = getattr(g, s[0])(*s[1:])
                except Dead as d: g.up(); g.shot('dead_' + here); g.trace(here, s, 'DEAD', d); out.append((here, s, d)); raise Dead(f'{here} {s}: {d}')
                p = g.player(); g.trace(here, s, f'{(g.frames - t) / g.fps:.0f} s', p.get('health'), p.get('keys'), p.get('bombs'), 'cheated ' + g.game()['cheated'], str(r)[:80]); out.append((here, s, r))
                if shots: g.shot(f'{len(out):03d}_{here}_{s[0]}')
        g.done = g.game()
        if then: then(g)
        return out, g.log(), g.done


def worlds(a):
    """What stands in the scripts of the maps: {map: [(class, name, {word: value})]}"""
    out = {}
    for z in sorted((a.data / 'duke/base').glob('db_*.zipfs')):
        z = zipfile.ZipFile(z)
        for n in z.namelist():
            m = re.fullmatch(r'/?maps/(\w+)/world\.scr', n.lower())
            if not m: continue
            out[m[1]] = l = []
            for cls, body in re.findall(r'\n  spawn (\w+) \{(.*?)\n  \}', z.read(n).decode('latin1').replace('\r', ''), re.S):
                v = {k: t.strip('"') for k, t in re.findall(r'\n    (\w+):(.*)', body)}; l.append((cls, v.get('name', ''), v))
    return out


def enemy(a, cls, places):
    """Everything an enemy should do, tried on up to five of those that stand in the maps: sees the player, attacks, hurts him, is hurt, dies, leaves something"""
    r = dict(sees=0, states=set(), hurts=0, by=set(), full=0, dies=0, leaves=set(), tried=[], shots=[], why=''); done = lambda: r['sees'] and r['hurts'] and r['dies']
    for n, (here, name) in enumerate(places):
        if done(): break
        try:
            with Game(a, f'enemy_{cls}_{n}') as g:
                g.start(); g.map(here); g.film(); e = [e for e in g.list() if e.name == name and e.cls == cls]
                if not e: r['why'] = f'{here} {name} is not there'; continue
                e = e[0]; r['tried'].append(here); r['full'] = e.health; spots = []
                for away in (150, 90, 250): spots = spots or g.beside(e.pos, away)
                if not spots: r['why'] = f'{here} {name}: no place beside {e.pos}'; continue
                g.say('give weap'); g.events(); full = float(g.player()['health'])
                for t in range(24):  # he only stands there, now on one side, now on the other
                    x = g.entity(e.uid); p = g.player()
                    if not x or not p: break
                    m = g.monster(e.uid)
                    if t % 8 == 0:
                        s = g.beside(x.pos, 150 if t < 16 else 70)
                        if s: g.place(s[t // 8 % len(s)], g.face_from(s[t // 8 % len(s)], x.pos))
                    if m: r['sees'] |= int(m['sees']); r['states'].add(int(m['state']))
                    if t == 5: r['shots'].append(g.shot('fight'))
                    g.say('give health 100'); g.seconds(0.5)
                    for v in g.events():
                        if v[0] == 'health' and v[2] == 'actor_player' and float(v[5]) < float(v[4]): r['hurts'] = max(r['hurts'], round(float(v[4]) - float(v[5])))
                        if v[0] == 'born' and ('proj' in v[2] or v[2] == 'actor_explo'): r['by'].add(v[2])
                e = g.entity(e.uid)
                if not e and 'hovermech' in cls and r['hurts'] and 'actor_explo' in r['by']: r['dies'] += 1; r['how'] = 'blows himself up'; continue
                if not e: r['why'] = f'{here} {name}: gone'; continue
                g.events(); t = g.fight(e.uid, 2, 100, limit=25)
                if t is None and cls in ('monst_rat', 'monst_gator', 'monst_roach', 'monst_pig'):  # too small for a man who stands
                    for i in range(24):
                        x = g.entity(e.uid); q = x and g.beside(x.pos, (60, 90)[i % 2])
                        if not x or x.health <= 0: t = i; break
                        if not q: g.step(20); continue
                        g.say('give health 100'); g.say('give ammo'); q = q[i // 2 % len(q)]; g.place(q, g.face_from(q, x.pos)); keys = (('down', 'attack'), ('kick',), ('pipebomb',))[i // 4 % 3]
                        g.down(*keys); g.step(45); g.up(); g.step(15)
                        x = g.entity(e.uid)
                        if not x or x.health <= 0: r['how'] = keys[-1] + ' ' + keys[0]; t = i; break
                if t is None: r['why'] = f'{here} {name}: does not die, {g.entity(e.uid)}'; g.shot('alive'); continue
                r['dies'] += 1; g.step(20); r['shots'].append(g.shot('dead')); g.seconds(2)
                r['leaves'] |= {v[2] for v in g.events() if v[0] == 'born' and re.match('ammo|ego|nuke|key|life|gun|gib|corpse|monst|actor_debris|jetpack|player_give|bomb|actor_gib', v[2])}
        except Dead as d: r['why'] = f'{here} {name}: {d}'[:600]
    r['ok'] = bool(done()); return r


TAKEN = {'ammo', 'ego', 'nuke', 'life', 'gun', 'jetpack', 'key', 'forcefield'}          # touched by a player who moves, they are gone
BROKEN = {'crate', 'barrel', 'roach_pod', 'breakable_adv', 'breakable_obstacle'}                        # shot, they break
AREAS = {'area_switch', 'area_teleport', 'area_ladder', 'area_damage', 'area_secret', 'area_waypoint', 'help_area', 'game_track_auto', 'monkey_bar', 'laser', 'area_cold', 'area_ice', 'area_force', 'mover_elect'}   # rope, water, pendulum: only drawn and moved


def switch_on(g, e, spots, pins):
    """The player goes into the area of a switch and presses `up` if it needs that: 'ok' when its signal goes out"""
    g.carried = set()
    if pins.get('signal'): return 'on before'
    g.events(); l = [s for s in spots if s[1] <= 1.0] or spots; seen = []
    def sent():
        for x in g.events():
            if x[0] == 'wire': g.carried.add(x[2]); seen.append(x[1] == e.uid)
        return any(seen) or bool(g.pins(e.uid).get('signal'))
    for q in (l[0], l[len(l) // 2], l[-1], l[len(l) // 4], l[len(l) * 3 // 4]):
        for up in (False, True):
            g.place(q[0]); g.step(15)
            if up: g.press('up', 6)
            if g.until(sent, 3 if up else 0.3, 0.1): return 'ok'
            if not g.player(): return 'the player died'
    return 'nothing'


def tour(a, here, only='.*', names=None):
    """One level: every thing in it that the player can do something with, one after the other: [(class, name, 'ok' | 'no way' | 'off' | what is wrong)]. Then what moved, and what the wires carried"""
    out = []; wires = set(); place = {}; moved = {}
    g = Game(a, 'tour_' + here); again = lambda: (g.map(here), g.film(30), g.say('give health 100'), g.step(5))
    def note():
        for x in g.events():
            if x[0] == 'wire': wires.add(x[2])
    def look():
        for e in g.list():
            if e.type & 1 and re.match(r'mover|platform|bobber|seesaw|stairs|hinged|slide|pendulum|security_camera|area_teleport|rope|obstacle|force_field|crate|blocker', e.cls):
                k = (e.cls, e.name); q = place.setdefault(k, e.pos); m = math.dist(q, e.pos)
                if m > moved.get(k, 0.5): moved[k] = m
                if e.cls in ('hinged_door', 'slide_door', 'seesaw') and k not in moved and any(g.pins(e.uid).get(x) for x in ('running', 'opened', 'cycling')): moved[k] = 1.0  # turns where it stands
    try:
        g.start(); again(); look(); todo = [(e.cls, e.name) for e in g.list() if e.name and e.cls in TAKEN | BROKEN | AREAS and re.fullmatch(only, e.cls) and (names is None or (e.cls, e.name) in names)]
        order = lambda c: (c[0] not in TAKEN, c[0] in ('area_switch',), c[0] in ('area_teleport', 'game_track_auto'), c[0] in BROKEN); ends = {n for e in g.list('end_part|map_change') for n in (e.name,)}
        for cls, name in sorted(todo, key=order):
            if g.game()['map'] != here or not g.player() or g.game()['mode'] != '7' or g.player()['health'] == '0': again()
            if g.ui() and any(w[1] == 'partend' for w in g.ui()): again()
            l = [e for e in g.list(cls) if e.name == name]
            if not l: out.append((cls, name, 'gone before')); continue
            if cls == 'ammo' and (g.player()['ammo'].split()[0] == '200' or g.player()['ammo'].split()[1] == '50' or g.player()['ammo'].split()[2] == '400'): again(); l = [e for e in g.list(cls) if e.name == name]
            e = l[0]; note(); g.say('give health 100'); r = 'no way'; p = g.player()
            if cls in BROKEN: g.say('give weap'); g.say('give ammo')
            if cls in TAKEN:
                s = g.near(e.pos, 130)
                if s:
                    for y in ((s[1][1], e.pos[1]) if s[3] else (e.pos[1],)):
                        g.place((s[1][0], y, s[1][2]), 270); g.walk(8); r = 'not taken'
                        if not g.entity(e.uid) or g.entity(e.uid).cls != cls or cls in ('jetpack', 'forcefield') and any(float(x) > 5 for x in g.player()['power'].split()): r = 'ok'; break
                    q = g.player()['ammo'].split()
                    if cls == 'ammo' and r != 'ok' and (q[0] == '200' or q[1] == '50' or q[2] == '400'): r = 'full'
            elif cls in BROKEN:
                for away in (100, 60, 160):
                    for q in g.beside(e.pos, away)[:2]:
                        if r == 'ok': break
                        r = 'does not break'; g.say('weap 2'); g.place(q, g.face_from(q, e.pos)); g.step(4)
                        for keys in (('attack',), ('down', 'attack'), ('kick',)):
                            g.down(*keys); g.step(70); g.up(); g.step(5); x = g.entity(e.uid)
                            if not x or x.cls != cls or any(v[0] == 'born' and re.match('actor_debris|actor_gib|actor_explo', v[2]) for v in g.events()): r = 'ok'; break
                if r != 'ok':  # behind something, or far from every track: pipe bombs
                    s = g.near(e.pos, 400); r = 'no way' if not s else 'out of reach' if s[0] > 200 else 'does not break'
                    for d in (-60, 60, 0):
                        x = g.entity(e.uid) if s and r != 'ok' else None
                        if not x: break
                        g.say('weap 1'); g.say('give health 100'); g.step(30); q = (s[1][0] + d, s[1][1] + 5, s[1][2]); g.place(q, g.face_from(q, e.pos) if d else 270.0); g.step(8); g.events(); g.press('attack', 3); g.step(35); g.press('attack', 4); g.step(50); x = g.entity(e.uid)
                        if not x or x.cls != cls or any(v[0] == 'health' and v[1] == e.uid for v in g.events()): r = 'ok'
            else:
                s = g.spots(e.uid); pins = g.pins(e.uid)
                if pins.get('area_active') == 0: r = 'off'
                elif s:
                    g.events(); q = s[0][0]; g.place(q); r = 'nothing'
                    if cls == 'area_switch':
                        r = switch_on(g, e, s, pins)
                        wires.update(g.carried)
                    elif cls == 'area_teleport':
                        g.step(30); far = lambda: g.player() and math.dist(tuple(map(float, g.player()['pos'].split())), q) > 150
                        if not far(): g.press('up', 6)
                        r = 'ok' if g.until(far, 5) else r
                    elif cls == 'area_ladder':
                        g.step(5); g.down('up'); r = 'ok' if g.until(lambda: g.player().get('state') in ('5', '6'), 2, 0.1) else r; g.up()
                        if r != 'ok': g.down('down'); r = 'ok' if g.until(lambda: g.player().get('state') in ('5', '6'), 2, 0.1) else r; g.up()
                    elif cls == 'area_waypoint':
                        g.step(30); c = g.game()['checkpoint']; r = 'ok' if name in c else f'{c}'
                    elif cls == 'area_secret':
                        n = int(p['secrets']); g.step(30); r = 'ok' if int(g.player()['secrets']) > n else r
                    elif cls == 'help_area': r = 'ok' if g.until(lambda: any(w[1] in ('help', 'hint') or 'help' in w[0] + w[1] + w[2] for w in g.ui()), 3) else f'{[w[:3] for w in g.ui()]}'
                    elif cls == 'game_track_auto': g.ride(e, q); r = 'ok' if g.player() else r
                    elif cls in ('area_damage', 'laser', 'mover_elect', 'area_cold'):
                        h = float(g.player()['health']); g.seconds(3); ev = g.events(); r = 'ok' if any(x[0] == 'health' and x[2] == 'actor_player' and float(x[5]) < float(x[4]) for x in ev) else r
                    else: g.seconds(1); r = 'entered'
                elif cls in ('monkey_bar', 'laser', 'mover_elect'):
                    s = g.near(e.pos, 400)
                    if s:
                        want = {'monkey_bar': '10'}.get(cls); r = 'nothing'; g.events()
                        for dy in (-60, -100, -20, -150):
                            for dx in (0, 30, -30) if cls != 'laser' else (0, -60, 60, -110, 110):
                                g.place((s[1][0] + dx, e.pos[1] + dy, s[1][2]), 270); g.step(2)
                                if want: g.press('up', 10)
                                else: g.step(30)
                                ev = g.events()
                                if want and g.player().get('state') == want: r = 'ok'
                                if not want and any(x[0] == 'wire' and x[1] in (e.uid, '-1') and 'dmg' in x[2] for x in ev): r = 'ok'
                                if not want and any(x[0] == 'health' and x[2] == 'actor_player' and float(x[5]) < float(x[4]) for x in ev): r = 'ok'
                                if r == 'ok': break
                            if r == 'ok': break
            out.append((cls, name, r)); note(); look()
        g.seconds(5); note(); look()
        names = {e.name: e.cls for e in g.list()}; r = {}
        for w in wires: c = names.get(w.rsplit('.', 1)[0]); r.setdefault(c, set()).add(w) if c else None
        return out, moved, r, {c: sum(1 for x in place if x[0] == c) for c in {x[0] for x in place}}
    except Dead as d: out.append(('DEAD', here, str(d)[:500])); return out, moved, {}, {}
    finally: g.quit() if g.p.poll() is None else None


HOLDS = ('health', 'weapons', 'ammo', 'keys', 'nukes', 'secrets', 'bombs', 'kills')     # of the player: what a save must bring back


def state(g):
    """What a save has to hold: the things of the level with place and health, and the player"""
    l = {}
    for e in g.list():
        if len(e.uid) < 11 and e.uid.isdigit() and e.type & 1 and e.cls not in ('actor_player', 'actor_camera', 'player_start') and not re.match('actor_proj|actor_expl|particle|decal|actor_debris|actor_gib|sound|actor_weap', e.cls): l.setdefault((e.cls, e.name), []).append((e.pos, e.health))
    p = g.player(); return l, {k: p.get(k) for k in HOLDS}, tuple(map(float, p['pos'].split()))


def changed(a, b, far=60):
    """What is different after loading; things that move or walk may have gone on for a few frames"""
    out = [f'{k}: {a[1][k]} -> {b[1][k]}' for k in HOLDS if a[1][k] != b[1][k]]
    if math.dist(a[2], b[2]) > 40: out.append(f'player {a[2]} -> {b[2]}')
    for k in sorted(set(a[0]) | set(b[0])):
        x, y = a[0].get(k, []), b[0].get(k, [])
        if len(x) != len(y): out.append(f'{k[0]} {k[1]}: {len(x)} -> {len(y)}'); continue
        for (p, h), (q, i) in zip(x, y):
            if math.dist(p, q) > far: out.append(f'{k[0]} {k[1]}: at {p} -> {q}')
            if h != i: out.append(f'{k[0]} {k[1]}: health {h} -> {i}')
    return out


def save_level(a, here):
    """One level: something is done in it, F5, other things are done, F9: everything is again as it was at F5. Gives what is different"""
    with Game(a, 'save_' + here) as g:
        g.start(); g.map(here); g.film(30); g.say('give weap'); g.step(5); did = 0
        items = [e for e in g.list() if e.cls in TAKEN]; cut = len(items) // 2
        def take(l):
            n = 0
            for e in l:
                s = g.near(e.pos, 130)
                if s and s[3]: g.place(s[1], 270); g.walk(6); x = g.entity(e.uid); n += not x or x.cls != e.cls
            return n
        def smash(l):
            for e in l:
                q = g.beside(e.pos, 100)
                if q: g.place(q[0], g.face_from(q[0], e.pos)); g.down('attack'); g.step(60); g.up(); g.step(5)
        things = [e for e in g.list() if e.cls in BROKEN or re.match(r'monst_\w+\d', e.cls)]
        did += take(items[:cut][:6]); g.say('weap 2'); g.step(30); smash(things[:3]); g.say('give health 100'); g.step(40)
        if g.game()['map'] != here or not g.player() or g.player()['health'] == '0':  # killed meanwhile: once more, carefully
            g.map(here); g.film(30); g.say('give weap'); g.step(5); things = []; take(items[:1]); g.say('give health 100'); g.step(40)
            if g.game()['map'] != here or not g.player() or g.player()['health'] == '0': return ['the player did not live to the save']
        ok = g.until(lambda: g.player().get('ground') == '1' and g.player().get('state') == '3' and g.game()['letterbox'] == '0', 10); g.say('quicksave'); g.step(1); before = state(g); at = g.game()['checkpoint']; g.step(3)
        moving = {k for k, l in state(g)[0].items() if k in before[0] and [x[0] for x in l] != [x[0] for x in before[0][k]]}  # these go on while the level is loaded
        if 'cannot quick-save' in g.log()[-2000:]: return [f'cannot be saved here: {g.player()}']
        take(items[cut:][:6]); smash(things[3:6]); between = changed(before, state(g))
        if g.game()['checkpoint'] != at: return [f'a newer checkpoint: {g.game()["checkpoint"]}']  # F9 goes there, as it should
        for i in range(3):
            g.say('quickload'); g.step(8)
            if g.game()['mode'] == '9': g.press('enter', 1); break
            g.seconds(3)
        if not g.until(lambda: g.in_level(here), 30, 0.02): raise Dead(f'{here}: not loaded: {g.game()}')
        return [d for d in changed(before, state(g)) if not any(d.startswith(f'{c} {n}: at ') for c, n in moving)], len(between), len(before[0])


def words(v): return re.sub('<[^>]*>', '', v['text']).strip() if v else None


def menus(a, name='menus'):
    """Every page of the menus: opened with the mouse, everything on it tried, closed again; what was set is still set in the next run. Gives what is wrong"""
    bad = []; seen = {}
    def want(ok, what):
        seen[what] = ok
        if not ok: bad.append(what)
    def go(g, item, page, over=None):
        if over and not g.view(item) or over: g.point(over, False); g.step(20)
        g.point(item); g.seconds(0.7); want(page in g.shown(), f'{page} opens'); g.shot(page.split(':')[0])
    def back(g, how, what):
        g.press('escape') if how == 'escape' else g.point(how); g.seconds(0.7); want('menu_main:screen' in g.shown(), f'{what}: back')
    with Game(a, name) as g:
        g.start(); g.seconds(1); want('menu_main:screen' in g.shown(), 'main menu'); g.shot('main')
        go(g, 10, 'menu_loadgame:screen'); back(g, 1, 'load game')
        d = [];
        for n in range(20): g.seconds(5); d.append((g.game()['map'], float(g.game()['loc_time'])))
        want(d[0][0] and any(y[1] < x[1] for x, y in zip(d, d[1:])), f'the demo behind the menu runs and begins again: {sorted({x[0] for x in d})}'); g.shot('demo')
        # settings of the game: every line changes what it says, and changes back
        go(g, 7, 'menu_game:screen', 3)
        for i in (30, 40, 50, 60, 70, 80):
            old = words(g.view(i)); g.point(i); new = words(g.view(i)); want(old != new, f'game options {i}: {old} -> {new}')
            if i == 30: g.point(i); want(words(g.view(i)) == old, f'game options {i}: back to {old}')
        for i in (10, 20): v = g.view(i)['at']; g.say(f'pointer {round((v[0] * 0.7 + v[2] * 0.3) * 640)} {round((v[1] + v[3]) / 2 * 480)}'); g.step(3); g.say('button 0'); g.step(8)
        g.shot('game_changed'); kept = {i: words(g.view(i)) for i in (30, 40, 50, 60, 70, 80)}; back(g, 2, 'game options, accept')
        go(g, 7, 'menu_game:screen', 3); want({i: words(g.view(i)) for i in kept} == kept, 'game options: shown as accepted'); g.point(80); back(g, 1, 'game options, cancel')
        go(g, 7, 'menu_game:screen', 3); want(words(g.view(80)) == kept[80], 'game options: cancel drops the change'); back(g, 'escape', 'game options, escape')
        # graphics
        go(g, 6, 'menu_graphics:screen', 3)
        # 4 widescreen view, 24 its percent, 6 vsync, 7 fullscreen, 101 overall quality, 9 render scale, 11 frame limit, 15 filter of textures
        text = lambda g: {i: words(g.view(i)) for i in (24, 6, 7, 101, 9, 11, 15)}; before = text(g)
        def slide(g, part): v = g.view(4)['at']; g.say(f'pointer {round((v[0] * (1 - part) + v[2] * part) * 640)} {round((v[1] + v[3]) / 2 * 480)}'); g.step(4); g.say('button 0'); g.step(8)
        for i in (6, 7, 9, 11, 15, 101): old = words(g.view(i)); g.point(i); g.step(10); want(words(g.view(i)) not in (old, None), f'graphics options {i}: {old} -> {words(g.view(i))}')
        rates = []
        for n in range(8): rates.append(words(g.view(11))); g.point(11); g.step(4)
        want(rates == '30 60 90 120 144 165 240 SCREEN'.split(), f'frame limit: {rates}')
        filters = []
        for n in range(4): filters.append(words(g.view(15)).strip('@').replace('i_', '').upper()); g.point(15); g.step(4)
        want(sorted(filters) == ['ANISOTROPIC', 'BILINEAR', 'NEAREST', 'TRILINEAR'], f'texture filter: {filters}'); slide(g, 0.99); want(words(g.view(24)) == '100', 'widescreen view: to 100'); g.press('left'); want(words(g.view(24)) == '95', 'widescreen view: a key goes back by 5')
        g.shot('graphics_changed'); back(g, 1, 'graphics options, cancel'); go(g, 6, 'menu_graphics:screen', 3); want(text(g) == before, f'graphics options: cancel drops the changes: {before} -> {text(g)}')
        slide(g, 0.5); back(g, 'escape', 'graphics options, escape'); go(g, 6, 'menu_graphics:screen', 3); want(text(g) == before, 'graphics options: escape drops the changes'); back(g, 1, 'graphics options, cancel again')
        with Game(a, name + '_quit') as q:  # ends while the page shows a value that nobody accepted
            q.start(); q.seconds(1); go(q, 6, 'menu_graphics:screen', 3); slide(q, 0.99); want(words(q.view(24)) == '100', 'widescreen view: to 100, then quit'); q.quit(); want('r_widescreen "100"' not in (q.dir / 'duke/base/config.cfg').read_text(encoding='latin1'), 'widescreen view: not kept when the program ends without ACCEPT')
        go(g, 6, 'menu_graphics:screen', 3); g.point(101); g.point(6); g.point(11); slide(g, 0.5); preset = text(g); want(preset[6] != before[6] and preset[24] not in ('0', None), f'graphics options: chosen {preset}'); back(g, 2, 'graphics options, accept')
        # controls: jump gets the key J
        go(g, 8, 'menu_controls:screen', 3); g.point(55); g.step(5); g.point(65); old = words(g.view(204)); g.point(204); g.step(20); g.shot('controls_asks'); g.say('key 0x24'); g.step(20); new = words(g.view(204))
        want('J' in new and 'CTRL' not in new, f'jump: {old} -> {new}'); g.shot('controls_changed'); g.point(211); g.press('escape'); g.step(20); back(g, 30, 'controls') if 'menu_controls:screen' in g.shown() else None
        # help, its pages, credits, quit
        go(g, 4, 'menu_help:screen', r'i_help'); pages = []
        for n in range(12):
            t = tuple((v['id'], words(v)) for w in g.ui() if w[1] == 'menu_help' for v in w[3] if v['text']); pages.append(t); g.shot(f'help{n}') if t not in pages[:-1] else None
            if not g.view(3): break
            g.point(3); g.step(15)
        want(len(set(pages)) >= 7, f'help: {len(set(pages))} pages'); g.point(2); g.step(10); back(g, 'escape', 'help')
        go(g, 15, 'menu_credits:screen', r'i_help'); g.seconds(6); g.shot('credits'); back(g, 'escape', 'credits')
        go(g, 5, 'quit:screen'); back(g, 2, 'quit, no'); g.trace(g.shown())
        want(g.game()['map'] == '', 'demos: off after the change')
        go(g, 5, 'quit:screen')
        try: g.point(3); g.seconds(2)
        except Dead: pass
        want(g.p.wait(20) == 0, 'quit, yes: the program ends')
    with Game(a, name, keep=True) as g:
        g.start(); g.seconds(1); go(g, 7, 'menu_game:screen', 3); now = {i: words(g.view(i)) for i in kept}; want(now == kept, f'game options after a new start: {kept} -> {now}'); back(g, 1, 'game options again')
        go(g, 6, 'menu_graphics:screen', 3); want(text(g) == preset, f'graphics after a new start: {preset} -> {text(g)}'); back(g, 1, 'graphics again')
        go(g, 8, 'menu_controls:screen', 3); seen['jump after a new start'] = words(g.view(204)); back(g, 30, 'controls again')  # the page may show the old key: input.cfg binds it again at every start, before config.cfg adds the new one (init.cfg of the original)
        g.map('e01p01_a01'); g.film(); y = float(g.player()['pos'].split()[1]); g.say('keydown 0x24'); g.step(15); up = float(g.player()['pos'].split()[1]) - y; g.say('keyup 0x24'); want(up > 30, f'J jumps by {up:.0f}')
        g.seconds(2); g.press('escape'); g.seconds(1); want(g.game()['mode'] == '10' and 'menu_main:screen' in g.shown(), f'menu over the game: {g.shown()}'); g.shot('menu_in_game'); t = g.player().get('time'); g.seconds(1); want(g.player().get('time') == t, 'the level stands still behind the menu')
        g.press('escape'); g.seconds(1); want(g.game()['mode'] == '7', 'and goes on')
        g.press('f1'); g.seconds(1); want(any('help' in s for s in g.shown()), f'F1: {g.shown()}'); g.shot('f1'); g.press('escape'); g.seconds(1); g.press('escape'); g.seconds(1); want(g.game()['mode'] == '7', f'back from F1: {g.game()["mode"]} {g.shown()}')
    return bad, seen


def saves(a, name='saves'):
    """NEW GAME in all three grades, F5 with a name, a part played to its end, the program closed; then LOAD GAME: the card, the page of the episodes, go on, F9, F10, play again, delete. Gives what is wrong"""
    bad = []; seen = {}
    def want(ok, what):
        seen[what] = ok
        if not ok: bad.append(what)
    def card(g, n=0): return words(g.view(300 + n)), words(g.view(400 + n))
    def keep(g, n):
        g.press('f5'); g.seconds(0.5); want('name:dialog' in g.shown(), f'{n}: F5 asks for a name'); g.shot('name')
        for _ in range(8): g.press('back', 2)
        g.type(n); g.step(5); g.shot('name_typed'); g.press('enter'); g.seconds(1); want(g.game()['name'] == n and g.game()['mode'] == '7', f'{n}: saved as {g.game()["name"]}')
    with Game(a, name) as g:
        g.start(); g.seconds(1)
        for n, (item, grade) in enumerate(((11, '0'), (13, '2'), (12, '1'), (11, '0'), (12, '1'))):
            if n: g.press('escape'); g.seconds(1)
            g.point(1, False); g.step(20); g.point(item); g.until(lambda: g.game()['map'] == 'e01_intro' and g.game()['mode'] == '7', 10); want(g.game()['difficulty'] == grade, f'NEW GAME {n}: grade {grade}')
            g.intro('e01p01_a01'); g.film(); g.seconds(1.5); keep(g, f'Game{n + 1}')
        for here, steps, way in CAMPAIGN[1:]:
            if here == 'e01p02_a01': break
            for s in steps + [way]: getattr(g, s[0])(*s[1:])
        g.seconds(2); items = [e for e in g.list('ego|ammo|nuke')]
        for e in items[:4]:
            s = g.near(e.pos, 130)
            if s: g.place(s[1], 270); g.walk(6)
        g.until(lambda: g.player().get('ground') == '1' and g.player().get('state') == '3', 5); g.press('f5', 1); before = state(g); g.seconds(1); want(g.game()['mode'] == '7' and 'cannot quick-save' not in g.log()[-3000:], 'F5 in part 2: saved without a question')
        g.press('escape'); g.seconds(1); g.point(5); g.seconds(1); g.shot('quit_in_game')
        try: g.point(3); g.seconds(3)
        except Dead: pass
        want(g.p.poll() is not None and g.p.wait(20) == 0, 'QUIT, YES out of a game')
    want(sorted(x.name for x in g.dir.rglob('*.sav')) == [f'game{n}.sav' for n in range(1, 6)], 'five files')
    with Game(a, name, keep=True) as g:
        g.start(); g.seconds(1); g.point(10); g.seconds(1); g.shot('load'); want(card(g)[0].startswith('GAME5'), f'the newest first: {card(g)}'); want('PART' in card(g)[1].upper() and '2' in card(g)[1][:14], 'its card says part 2')
        down = g.view(4); want(down is not None, 'an arrow to more games'); g.point(4); g.seconds(0.5); g.shot('load_more'); want((card(g)[0] or '').startswith('GAME1'), f'the fifth after the arrow: {card(g)}'); g.point(3); g.seconds(0.5)
        g.point(200); g.seconds(1); want('menu_episode:screen' in g.shown(), 'the page of the episodes'); g.shot('episode'); g.point(1); g.seconds(1); want('menu_loadgame:screen' in g.shown(), 'and back'); g.point(200); g.seconds(1)
        for i in (12, 14): v = g.view(i); g.point(i) if v else None; g.step(10); g.shot(f'episode_part{i - 9}'); seen[f'part {i - 9}'] = words(g.view(500))
        g.point(11); g.step(10); g.point(3); want(bool(g.until(lambda: g.in_level('e01p02_a01'), 30, 0.02)), f'goes on in e01p02_a01: {g.game()["map"]}'); d = changed(before, state(g)); want(not d, f'as it was at F5: {d}'); g.shot('goes_on')
        # F9 and F10
        g.seconds(1); g.place(g.near(items[-1].pos, 400)[1]) if g.near(items[-1].pos, 400) else None; g.step(20); g.press('f9'); g.seconds(0.5); want(g.game()['mode'] == '9', 'F9 asks'); g.shot('f9'); g.press('enter', 1); g.until(lambda: g.in_level('e01p02_a01'), 30, 0.02); d = changed(before, state(g)); want(not d, f'F9: {d}')
        g.seconds(1); g.press('f10'); g.seconds(0.5); want(g.game()['mode'] == '9', 'F10 asks'); g.shot('f10'); g.press('enter', 1); g.until(lambda: g.in_level('e01p02_a01') and len(g.list('ego|ammo|nuke')) >= len(items), 30, 0.1); want(len(g.list('ego|ammo|nuke')) == len(items), f'F10: the part begins again with all its things: {len(g.list("ego|ammo|nuke"))} of {len(items)}')
        # the first part once more
        g.seconds(1); g.press('escape'); g.seconds(1); g.point(10); g.seconds(1); g.point(200); g.seconds(1); want('menu_episode:screen' in g.shown(), f'the page of the episodes over a game: {g.shown()}'); g.point(10); g.step(10); g.shot('episode_replay'); g.point(2); want(bool(g.until(lambda: g.in_level('e01_intro'), 30, 0.1)), f'play again part 1, from the intro: {g.game()["map"]}'); g.intro('e01p01_a01')
        # delete the newest: NO, then YES
        g.film(); g.seconds(1); g.press('escape'); g.seconds(1); g.point(10); g.seconds(1); n = len(list(g.dir.rglob('*.sav')))
        g.point(500); g.seconds(0.5); want('delete:dialog' in g.shown(), f'delete asks: {g.shown()}'); g.shot('delete'); g.point(1); g.seconds(0.5); want(len(list(g.dir.rglob('*.sav'))) == n, 'NO keeps it')
        g.point(500); g.seconds(0.5); g.point(2); g.seconds(0.5); want(len(list(g.dir.rglob('*.sav'))) == n - 1, f'YES deletes one: {[x.name for x in g.dir.rglob("*.sav")]}'); g.shot('deleted')
    return bad, seen


WEAPONS = ['golden_eagle', 'pipe_bomb', 'shotgun', 'assault_rifle', 'glopp_ray', 'rocket_launcher', 'pulse_cannon']  # scripts/player.def; an eighth, x3000: hidden() below


def weapons(a, name='weapons', here='e01p01_a02'):
    """Every weapon in the hand of the player, shot at an enemy; the kick, the jetpack, looking and zooming: [(what, ok, notes)]"""
    out = []
    with Game(a, name) as g:
        g.start(); far = lambda: min((e for e in g.list(r'monst_pigoid\d')), key=lambda e: abs(e.pos[0] - 5000))
        def begin(n): g.map(here); g.film(); g.say('give weap'); g.step(30); g.say('give ammo'); g.say(f'weap {n}'); g.step(60); return g.player(), far()
        def beside(e, d, k=0): x = g.entity(e.uid) or e; s = g.beside(x.pos, d); q = s[k % len(s)]; g.place(q, g.face_from(q, x.pos))
        for n, what in enumerate(WEAPONS):
            p, e = begin(n); g.events(); used = None
            for k in range(6):
                beside(e, 220 if n == 1 else 170, k); g.say('give health 100')
                if n == 1: g.press('attack', 10); g.step(45); g.press('attack', 6); g.step(12); used = used or g.player()['ammo']; g.shot('weapon1') if not k else None; g.step(40)
                else: g.down('attack'); g.step(45); used = used or g.player()['ammo']; g.shot(f'weapon{n}') if not k else None; g.up(); g.step(20)
                x = g.entity(e.uid)
                if not x or x.health <= 0: break
            ev = g.events(); born = sorted({v[2] for v in ev if v[0] == 'born' and re.match('actor_proj|actor_expl|monst', v[2])}); hit = [float(v[4]) - float(v[5]) for v in ev if v[0] == 'health' and v[1] == e.uid]
            small = n == 4 and (any(v[0] == 'born' and v[2] == 'monst_pig' for v in ev) or not x)
            out.append((what, p['hand'] == str(n) and used != p['ammo'] and (small or bool(hit) and (not x or x.health <= 0)), dict(hand=p['hand'], ammo=f'{p["ammo"]} -> {used}', born=born, hits=hit[:6])))
        begin(3); g.press('pipebomb', 10); hands = []
        for i in range(10): g.step(12); hands.append(g.player()['hand'])
        out.append(('pipe bomb with its own key, then the weapon again', '1' in hands and hands[-1] == '3', ' '.join(hands)))
        p, e = begin(0); g.events()
        for k in range(12):
            beside(e, 45, k); g.press('kick', 6); g.step(40); x = g.entity(e.uid)
            if not x or x.health <= 0: break
        out.append(('kick', not x or x.health < e.health, [round(float(v[4]) - float(v[5])) for v in g.events() if v[0] == 'health' and v[1] == e.uid]))
        g.map(here); g.film(); g.say('give jetpack'); g.step(10); p = g.player(); y = float(p['pos'].split()[1]); g.down('up'); g.step(60); q = g.player(); g.shot('jetpack'); g.up(); g.press('jump', 4); g.seconds(2); r = g.player()
        out.append(('jetpack', q['state'] == '12' and float(q['pos'].split()[1]) > y + 30 and float(q['power'].split()[0]) < float(p['power'].split()[0]) and r['ground'] == '1', f'{y:.0f} -> {q["pos"].split()[1]}, power {p["power"]} -> {q["power"]}, state {q["state"]}, then {r["pos"].split()[1]}'))
        eye = lambda: g.list('actor_camera')[0].pos
        g.map(here); g.film(); g.seconds(5); c = eye(); g.down('zoom'); g.seconds(1); z = eye(); g.shot('zoom'); g.up(); g.seconds(5); e = eye(); g.down('look', 'right'); g.seconds(1); d = eye(); g.up()
        out.append(('look', math.dist(c, d) > 40, f'{c} -> {d}')); out.append(('zoom', math.dist(c, z) > 40 and math.dist(c, e) < 5, f'{c} -> {z} -> {e}'))
    return out


def death(a, here='e01p01_a02', name='death'):
    """The player reaches a checkpoint, takes things, is killed by an enemy and by a fall, and goes on at the checkpoint as he was there: [(what, ok, notes)]"""
    out = []
    with Game(a, name) as g:
        g.start(); g.map(here); g.film(); g.seconds(1)
        for how in ('an enemy', 'an area_damage'):
            w = [e for e in g.list('area_waypoint') if g.pins(e.uid).get('area_active', 1) and g.spots(e.uid)]
            if how == 'an enemy' and w: g.enter(w[0].uid); g.until(lambda: g.player().get('ground') == '1', 5); g.seconds(1)
            before = state(g); took = 0
            for e in [e for e in g.list() if e.cls in ('ammo', 'ego', 'nuke')][:4]:
                s = g.near(e.pos, 130)
                if s and s[3]: g.place(s[1], 270); g.walk(6); took += not g.entity(e.uid)
            if how == 'an enemy':
                e = min(g.list(r'monst_pigoid\d'), key=lambda e: math.dist(e.pos, before[2])); s = g.beside(e.pos, 120); g.place(s[0], g.face_from(s[0], e.pos)); g.events(); hits = 0
                for i in range(240):
                    g.step(15); hits += sum(v[0] == 'health' and v[2] == 'actor_player' for v in g.events())
                    if g.player().get('health') == '0' or g.player().get('state') == '0': break
            else:
                d = [(e, g.spots(e.uid)) for e in g.list('area_damage') if float(g.get(e.uid, 'damage') or 0) >= 500]; d = [x for x in d if x[1]]; hits = 1
                if not d: out.append((how, False, 'none in ' + here)); break
                g.place(d[0][1][0][0], 270); g.step(20)
            p = g.player(); dead = p.get('health') == '0' or p.get('state') == '0'; g.step(30); g.shot('dead_' + how.split()[1]); t = g.frames
            again = g.until(lambda: g.in_level(here) and g.player().get('health') not in ('0', None) and g.player().get('state') != '0', 40); g.step(5); after = state(g); g.shot('again_' + how.split()[1])
            diff = [d for d in changed(before, after, 200) if not d.startswith('health:')]  # he comes back with full health
            out.append((how, dead and took and hits and again and not diff, dict(took=took, hits=hits, dead=dead, again=f'{(g.frames - t) / g.fps:.0f} s', different=diff[:8])))
    return out


def hidden(a, g):
    """What the hardest game with all nukes leaves behind, from the menu after the credits: the marks on the card, and the X3000 when a part is played again: [(ok, notes)]"""
    out = [(g.game()['mode'] == '6', 'the menu after the credits')]; g.point(10); g.seconds(1); g.shot('load_finished'); marks = [words(v) for v in (g.view(300), g.view(400), g.view(500)) if v]; out.append(('H' in (marks[1] or '')[-8:], f'the mark H on the card: {marks}'))
    g.point(200); g.seconds(1); g.shot('episode_finished'); g.point(10); g.step(10); g.point(2)
    if not g.until(lambda: g.in_level('e01_intro'), 30, 0.1): return out + [(False, f'part 1 does not begin: {g.game()} {g.shown()}')]
    g.intro('e01p01_a01'); g.film(); g.seconds(1); p = g.player(); out.append((p['weapons'][7] == '1', f'weapons in a part played again: {p["weapons"]}')); g.say('give ammo'); g.say('weap 7'); g.seconds(1)
    e = min(g.list(r'monst_pigoid\d'), key=lambda e: math.dist(e.pos, tuple(map(float, p['pos'].split())))); g.events(); s = g.beside(e.pos, 170); g.place(s[0], g.face_from(s[0], e.pos)); before = g.player(); g.down('attack'); g.step(40); g.shot('x3000'); g.step(60); g.up(); g.step(30); ev = g.events(); x = g.entity(e.uid)
    out.append((before['hand'] == '7' and (not x or x.health < e.health), f'X3000 in hand {before["hand"]}, ammo {before["ammo"]} -> {g.player()["ammo"]}, enemy {e.health} -> {x and x.health}, {sorted({v[2] for v in ev if v[0] == "born"})[:8]}'))
    # the last part again: the next nuke opens the way to the hidden boss
    g.press('escape'); g.seconds(1); g.point(10); g.seconds(1); g.point(200); g.seconds(1); g.point(33); g.step(10); g.shot('last_part'); g.point(2)
    if not g.until(lambda: g.in_level('e08p03_a01'), 30, 0.1): return out + [(False, f'the last part does not begin: {g.game()} {g.shown()}')]
    g.film(); g.say('give nuke 1'); g.step(5)
    for here, steps, way in [c for c in CAMPAIGN if c[0] == 'e08p03_a01']:
        for s in steps + [way]: getattr(g, s[0])(*s[1:])
    try: out.append((True, 'the hidden boss: ' + g.wozma()))
    except Dead as d: return out + [(False, f'the hidden boss: {d}')]
    g.seconds(2); return out + [(not g.pins(g.named('auto_track1', 'game_track_auto').uid).get('area_active'), 'the way to him is closed again')]


def cars(a, here):
    """The things that drive along a street of episode 2 run over a player who stands in their way: (ok, notes)"""
    with Game(a, 'cars_' + here) as g:
        g.start(); g.map(here); g.film(); g.say('give health 100'); seen = {}
        for i in range(25 * 20):
            g.step(3)
            for e in g.list('obstacle'): seen.setdefault(e.name, []).append(e.pos)
        way = [(s[0], n, s[1]) for n, l in seen.items() for p, q in list(zip(l, l[1:]))[::4] if math.dist(p, q) > 3 for s in (g.near(p, 90),) if s and s[3]]
        if not way: return False, 'nothing drives where the player can stand'
        way.sort(key=lambda w: w[0]); g.events()
        for i in range(40 * 20):
            if i % 200 == 0: g.place(way[min(i // 200, len(way) - 1)][2], 270)
            g.step(3)
            if g.player().get('health') == '0': g.shot('hit'); return True, f'{len({n for _, n, _ in way})} of {len(seen)} drive where the player can stand; he is run over'
        return False, 'nothing hits the player'


ENOUGH = {'ok', 'full', 'on before', 'off', 'gone before', 'entered'}     # answers of tour() that are as they should be
def bars(a, level):
    """Hang on every monkey bar of a level and hold a direction for six seconds: he has to move on evenly, never fall back to where a swing began"""
    r = []
    with Game(a, 'bars_' + level) as g:
        here = lambda: tuple(map(float, g.player()['pos'].split()))
        g.start(); g.map(level); g.say('god')
        for _ in range(40):  # some levels begin with a scene
            if g.player().get('state') != '0': break
            g.seconds(1)
        for e in g.list('monkey_bar'):
            for key in ('left', 'right'):
                s = g.near(e.pos, 600)
                for dx, dy in [(dx, dy) for dy in (-60, -100, -20, -150) for dx in (0, 40, -40, 100, -100, 200, -200)] if s else []:
                    g.place((s[1][0] + dx, e.pos[1] + dy, s[1][2]), 270); g.step(2); g.press('up', 10)
                    if g.player().get('state') == '10': break
                else: continue
                g.seconds(.6); at = [here()]; g.down(key)
                while len(at) < 180 and g.player().get('state') == '10': g.step(2); at.append(here())
                g.up(key); way = [math.dist((q[0], q[2]), (at[0][0], at[0][2])) for q in at]
                r.append((e.name, key, max(way), [round(x - y) for x, y in zip(way, way[1:]) if y < x - 8]))
        g.quit()
    return r

CHECKS = {}


def check(f): CHECKS[f.__name__[6:]] = f; return f
def level_names(a): return [m for m in worlds(a) if not re.search('sky|stats|intro|e08p03_a03', m)]
def side_by_side(f, l, n=4):
    def one(x):
        try: return f(x)
        except Dead as d: return d
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(n) as ex: return list(zip(l, ex.map(one, l)))


@check
def check_campaign(a):
    """The whole game from NEW GAME to the credits and the menu, as --difficulty; about ten minutes"""
    out, log, end = campaign(a, f'campaign{a.difficulty}', a.difficulty); return [(end['mode'] == '6', f'{len(out)} steps, {out[-1][2]}')]


@check
def check_nukes(a):
    """The same as the hardest game with all nukes: the hidden boss, the hidden weapon"""
    out = []; log = campaign(a, 'allnukes', 2, nukes=True, then=lambda g: out.extend(hidden(a, g)))[0]; return [(True, f'{len(log)} steps')] + out


@check
def check_enemies(a):
    """Every class of enemy sees, attacks, hurts, is hurt and dies"""
    by = {}
    for m, l in worlds(a).items():
        for c, n, v in l:
            if c.startswith('monst_') and n and 'talker' not in c and not c.endswith('B') and 'boss' not in c: by.setdefault(c, {}).setdefault(m, n)
    return [(not isinstance(r, Dead) and r['ok'], f'{c}: {r if isinstance(r, Dead) else {k: v for k, v in r.items() if k != "shots"}}') for c, r in side_by_side(lambda c: enemy(a, c, list(by[c].items())[:3] + list(by[c].items())[:-4:-1]), sorted(by))]


@check
def check_things(a):
    """Everything a player can use, in every level; about twenty minutes. The notes are for a person: 'no way' and the like are mostly things out of reach"""
    out = []
    for m, r in side_by_side(lambda m: tour(a, m), level_names(a)):
        bad = [r] if isinstance(r, Dead) else [x for x in r[0] if x[2] not in ENOUGH]; out.append((not any(isinstance(x, Dead) or x[0] == 'DEAD' for x in bad), f'{m}: {len(r[0]) if not isinstance(r, Dead) else 0} things, {len(bad)} to look at {[(x[1], x[2]) for x in bad if not isinstance(x, Dead)][:12] or bad}'))
    return out


@check
def check_keep(a):
    """Every level: something is done, F5, more is done, F9, everything is as it was"""
    out = []
    for m, r in side_by_side(lambda m: save_level(a, m), level_names(a)):
        fine = not isinstance(r, Dead) and (r[0] == [] or str(r[0]).startswith(('cannot be saved here', 'a newer checkpoint'))); out.append((fine, f'{m}: {str(r)[:300]}'))
    return out


@check
def check_death(a): return [(ok, f'{m} killed by {how}: {n}') for m, r in side_by_side(lambda m: death(a, m, 'death_' + m), ['e01p01_a02', 'e08p01_a01']) for how, ok, n in (r if not isinstance(r, Dead) else [('?', False, r)])]
@check
def check_cars(a): return [(r[0], f'{m}: {r[1]}') if not isinstance(r, Dead) else (False, f'{m}: {r}') for m, r in side_by_side(lambda m: cars(a, m), ['e02p01_a02', 'e02p01_a03', 'e02p02_a01', 'e02p02_a02'])]
@check
def check_bars(a):
    r = side_by_side(lambda m: bars(a, m), ['e01p01_a02_r01', 'e02p01_a01', 'e02p02_a02'])
    return [x for m, l in r for x in ([(False, f'{m}: {l}')] if isinstance(l, Dead) or not l else [(not back and max(x[2] for x in l) > 200, f'{m} {n} {k}: {far:.0f} units, falls back {back}') for n, k, far, back in l])]
@check
def check_weapons(a): return [(ok, f'{w}: {n}') for w, ok, n in weapons(a)]
@check
def check_menus(a): bad, seen = menus(a); return [(True, f'{len(seen)} answers')] + [(False, b) for b in bad]
@check
def check_saves(a): bad, seen = saves(a); return [(True, f'{len(seen)} answers')] + [(False, b) for b in bad]


def main():
    import argparse
    p = argparse.ArgumentParser(description=__doc__); p.add_argument('names', nargs='*'); p.add_argument('--exe', type=Path, default=ROOT / 'build/run/pc/dukemp.exe'); p.add_argument('--data', type=Path, default=MAIN / 'assets/gog'); p.add_argument('--difficulty', type=int, default=1); p.add_argument('--window', default='640x480'); a = p.parse_args(); ok = True
    if not a.names: print(*(f'{n:10} {(f.__doc__ or "").strip()}' for n, f in CHECKS.items()), sep='\n')
    for n in a.names:
        try: l = CHECKS[n](a)
        except Dead as d: l = [(False, d)]
        for good, text in l: ok &= bool(good); print('ok    ' if good else 'FAILED', f'{n}: {text}', flush=True)
    sys.exit(not ok)


if __name__ == '__main__': main()
