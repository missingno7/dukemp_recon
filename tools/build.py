"""Build the whole game from our source: every module compiled and linked, nothing taken from the original files.

  python -I tools/build.py [MODULE...]        compile and link (default: all modules, 15 seconds; a second run 5), then check that all imports resolve
  python -I tools/buildcheck.py               compare the result with the originals (the build itself never reads them)
  python -I tools/build.py --order MODULE     diagnosis: the link order that the original shows (tools/whole.py), to be written into config/link.json
  options: --near DIR   functions that do not match yet (default near/)     --force   link although names are undefined (diagnosis only, exit code 1)

Input: src/, config/units*.json (units and flags), config/link.json (order of objects, libraries, options, place of the file), the pinned toolchain, the DirectX 8.0 libraries,
the pinned archives of Xiph.Org (ogg, vorbis, vorbisfile; built as tools/libsrc.py does). Import libraries are those LINK writes for OUR modules, whose exports come from
__declspec(dllexport) in the source. Exception: granny.dll is a library of RAD Game Tools without source. Its import library is made from the names our skmod uses.
Output: build/standalone/game/ in the layout of the installation (only what we built; nothing is run), build/standalone/work/ (objects, maps, import libraries).

NEAR: a function without a match is not in src/. One file per function in the overlay directory: comment lines `// unit: src/...` (where it belongs) and `// before: <line>`
(the line of the unit it stands in front of; without it: end of the file), then its text. The build puts it into a copy of the unit and lists it as "not matched". It never counts.
"""
import collections, hashlib, json, os, re, shutil, struct, subprocess, sys, threading, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, lane, libsrc, masm, nasm
from coff import Obj, archive_members
from match import PROFILES
from pelib import ROOT, Module, pefile

OUT = ROOT / 'build/standalone'; WORK, GAME = OUT / 'work', OUT / 'game'
CONF = ROOT / 'config/link.json'
XIPH = {'ogg': 'sys/ogg.dll', 'vorbis': 'sys/vorbis.dll', 'vorbisfile': 'sys/vorbisfile.dll'}      # the installation has a second copy of each beside the program
JOBS = 5                                                                                            # compilers at once
SYSTEM = {'kernel32.dll', 'user32.dll', 'gdi32.dll', 'winmm.dll', 'wsock32.dll', 'msvcrt.dll', 'dsound.dll', 'dinput8.dll', 'd3d8.dll', 'advapi32.dll'}
DX = 'C:/tools/dx81sdk/lib'                                                                          # DirectX 8.1, as the original
CL = threading.BoundedSemaphore(JOBS)


def digest(*a): return hashlib.sha256(b'\0'.join(x if isinstance(x, bytes) else str(x).encode() for x in a)).hexdigest()


# ---- functions that do not match

def near(d):
    """{unit: [(file, text, line it stands in front of)]}"""
    out = collections.defaultdict(list)
    for p in sorted(Path(d).glob('*.cpp')):
        t = p.read_text(encoding='latin1').replace('\r\n', '\n'); u = re.search(r'^// unit: (\S+)', t, re.M); b = re.search(r'^// before: (.*\S)', t, re.M)
        if not u: raise SystemExit(f'{p}: no line "// unit: src/..."')
        out[u[1]].append((p, t, b and b[1]))
    return out


def merged(src, parts):
    t = src.read_text(encoding='latin1').replace('\r\n', '\n')
    for p, x, before in parts:
        if not before: t += '\n' + x; continue
        c = [m.start() for m in re.finditer(rf'^{re.escape(before)}[ \t]*$', t, re.M)]
        if len(c) != 1: raise SystemExit(f'{p}: the line "{before}" stands {len(c)} times in {src}')
        t = t[:c[0]] + x + '\n' + t[c[0]:]
    return t


# ---- compile

class Compiler:
    def __init__(s, over):
        s.over, s.text, s.direct, s.done = over, {}, {}, collections.Counter(); s.store = WORK / 'cache'; s.store.mkdir(parents=True, exist_ok=True)
        s.pin = lane.text(ROOT / 'config/toolchain.json') + lane.text(ROOT / 'tools/cc.py')
    def read(s, p):
        if p not in s.text: s.text[p] = Path(p).read_bytes()
        return s.text[p]
    def cached(s, key, make):
        f = s.store / key
        if f.exists(): s.done['cached'] += 1; return f
        with CL: b = make()
        t = f.with_suffix('.tmp'); t.write_bytes(b); t.replace(f); s.done['compiled'] += 1; return f
    def unit(s, u):
        """file with the object of a unit"""
        src = (ROOT / u['src']).resolve(); fl = PROFILES[u.get('profile', 'dll')] + u.get('flags', []); x = merged(src, s.over[u['src']]) if u['src'] in s.over else None
        h = digest(s.pin, repr(fl), u['src'], x or '', *(y for p in sorted(lane.closure(str(src), s.read, s.direct)) for y in (os.path.relpath(p, ROOT), s.read(p))))
        def make():
            try: return cc.build(x, fl, include=(src.parent, ROOT / 'src', ROOT / 'src/include'), name=src.name) if x else cc.build(src, fl)
            except cc.CompileError as e: raise SystemExit(f"{u['src']}{' with ' + ', '.join(q.name for q, _, _ in s.over[u['src']]) + ' (is the function in src/ now? then delete the overlay file)' if x else ''}: {str(e)[-1500:]}")
        return s.cached(h, make)
    def asm(s, u):
        src = ROOT / u['src']; h = digest(s.pin, repr(nasm.OPTIONS), *(p.read_bytes() for p in sorted(src.parent.glob('*')) if p == src or p.suffix == '.inc'))
        return s.cached(h, lambda: nasm.assemble(src))
    def masm(s, u): src = ROOT / u['src']; return s.cached(digest(s.pin, repr(masm.OPTIONS), src.read_bytes()), lambda: masm.assemble(src))


# ---- link

def link(key, c, objs, lib, force):
    """objs: [(name, file)]; lib: {module: import library}. Returns undefined names."""
    d = WORK / key; shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True); names = []
    for i, (n, f) in enumerate(objs): names.append(f'{i:03}_{n}.obj'); shutil.copyfile(f, d / names[-1])
    libs = [str(lib[x]) if x in lib else x for x in c['libs']]; env = cc.env(d); env['LIB'] = f"{DX};{env['LIB']}"; out = Path(c['out']).name
    # the libraries of the project settings come first, the C runtime last (default library of the objects)
    a = [*libs, '/nologo', '/machine:I386', *([] if out.endswith('.exe') else ['/dll']), *c.get('options', ['/opt:ref']), *(['/force'] if force else []), f'/out:{out}', f'/implib:{key}.lib', f'/map:{key}.map', *names]
    (d / 'link.rsp').write_text('\n'.join(a))
    r = subprocess.run([str(libsrc.linker(cc.TREE)), '@link.rsp'], cwd=d, env=env, capture_output=True, text=True, errors='replace', stdin=subprocess.DEVNULL); (d / 'link.log').write_text(r.stdout)
    miss = sorted({x[0] or x[1] for x in re.findall(r'unresolved external symbol (?:"[^\n]*" \((\S+)\)|(\S+))', r.stdout)}); other = [l for l in r.stdout.splitlines() if re.search(r'(error|warning) LNK', l) and 'LNK2001' not in l and 'LNK4006' not in l and 'LNK4088' not in l and 'LNK1120' not in l]
    return miss, other, (d / out if r.returncode == 0 and (d / out).exists() else None)


def granny(d, objs):
    """import library for the functions of granny.dll that our objects call; LIB /def cannot make these names, so link empty __stdcall functions"""
    ns = sorted({y.name[6:] for f in objs for y in Obj(f.read_bytes()).symbols.values() if y.section == 0 and re.match(r'__imp__Granny\w+@\d+$', y.name)}); d.mkdir(parents=True, exist_ok=True)
    args = lambda n: ', '.join(['int'] * (int(n.split('@')[1]) // 4)) or 'void'
    (d / 'stub.obj').write_bytes(cc.build(''.join(f'extern "C" __declspec(dllexport) void __stdcall {n[1:].split("@")[0]}({args(n)}) {{}}\n' for n in ns), PROFILES['dll']))
    r = subprocess.run([str(libsrc.linker(cc.TREE)), '/nologo', '/dll', '/machine:I386', '/noentry', '/nodefaultlib', '/out:granny.dll', '/implib:granny.lib', 'stub.obj'], cwd=d, env=cc.env(d), capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if r.returncode: raise SystemExit(r.stdout)
    (d / 'granny.dll').unlink(); return d / 'granny.lib', ns


def xiph(pool):
    """ogg, vorbis and vorbisfile from the archives; kept while the archives, flags and tools are the same"""
    d = WORK / 'xiph'; key = digest(lane.text(ROOT / 'config/toolchain.json'), libsrc.PIN[libsrc.OGG], libsrc.PIN[libsrc.VORBIS], libsrc.TREE, repr(libsrc.CFLAGS), lane.text(ROOT / 'tools/libsrc.py')); s = d / 'key'
    if not s.exists() or s.read_text() != key:
        r = libsrc.case(libsrc.OGG, libsrc.VORBIS, libsrc.TREE, pool, [x.replace('/YX', '-YX') for x in libsrc.CFLAGS]); bad = {k: v for k, v in r.items() if not isinstance(v, Path)}
        if bad: raise SystemExit(f'Xiph: {bad}')
        shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True)
        for k, v in r.items():
            for e in ('dll', 'lib', 'map'): shutil.copyfile(v.with_suffix('.' + e), d / f'{k}.{e}')
        s.write_text(key)
    return d


def install(f, to): (GAME / to).parent.mkdir(parents=True, exist_ok=True); shutil.copyfile(f, GAME / to)


def order(key, c, us):
    """units in link order; a unit that config/link.json does not name yet stands at the end"""
    have = {u['src']: u for u in us}; ks = [n for n in c['objects'] if n in have or n is None]; new = [n for n in have if n not in c['objects']]; gone = [n for n in c['objects'] if n and n not in have]
    if new or gone: print(f'{key}: config/link.json is not up to date: not in it {new}, no unit any more {gone}')
    return [(n, have.get(n)) for n in ks + new]


def build(want, over, force):
    """{module: (undefined names, other messages, file)}"""
    conf = json.loads(CONF.read_text()); units = [u for p in sorted((ROOT / 'config').glob('units*.json')) for u in json.loads(p.read_text())['units']]; need = set(); todo = list(want)
    while todo:
        k = todo.pop()
        if k not in need: need.add(k); todo += [x for x in conf.get(k, {}).get('libs', []) if x in conf or x in XIPH]
    C = Compiler(over); pool, cl = ThreadPoolExecutor(12), ThreadPoolExecutor(JOBS); done, lib = {}, {}; t = time.time()
    if need & set(XIPH):
        d = xiph(cl)
        for k, o in XIPH.items(): install(d / f'{k}.dll', o); install(d / f'{k}.dll', Path(o).name); lib[k] = d / f'{k}.lib'
    objs = {}
    for k in need & set(conf):
        us = order(k, conf[k], [u for u in units if u['module'] == k])
        objs[k] = [(Path(n).stem if n else 'empty', cl.submit(C.unit, u) if u else cl.submit(C.cached, digest(C.pin, 'empty'), lambda: cc.build('', PROFILES['dll']))) for n, u in us]
        objs[k] += [(Path(u['src']).stem, cl.submit(C.asm, u)) for u in nasm.units() if u['module'] == k]; objs[k] += [(Path(u['src']).stem, cl.submit(C.masm, u)) for u in masm.units() if u['module'] == k]
    objs = {k: [(n, f.result()) for n, f in v] for k, v in objs.items()}; print(f"{C.done['compiled']} units compiled, {C.done['cached']} from the cache, {time.time() - t:.0f} s")
    if 'skmod' in need: lib['granny'], names = granny(WORK / 'granny', [f for _, f in objs['skmod']])
    left = need & set(conf)
    while left:                                                    # a module is linked when the import libraries of the modules it uses are there
        now = [k for k in left if not (set(conf[k]['libs']) & left)]
        if not now: raise SystemExit(f'modules need each other: {sorted(left)}')
        for k, r in zip(now, pool.map(lambda k: link(k, conf[k], objs[k], lib, force), now)):
            done[k] = r; left.discard(k); f = GAME / conf[k]['out']; f.unlink(missing_ok=True)
            if r[2]: install(r[2], conf[k]['out']); lib[k] = WORK / k / f'{k}.lib'
            elif bad := [x for x in left if k in conf[x]['libs']]: print(f'{k} does not link, so not tried: {sorted(bad)}'); left -= set(bad)
    return conf, done


def resolve(conf):
    """every import of every module: exported by another of our modules, by the Windows of this computer, or one of the names of granny.dll"""
    have = {}; win = Path(os.environ['SystemRoot']) / 'SysWOW64'; bad = []; todo = {k: GAME / c['out'] for k, c in conf.items()} | {k: GAME / o for k, o in XIPH.items()}; pes = {}
    for k, f in todo.items():
        if f.exists():
            p = pes[k] = pefile.PE(str(f)); e = getattr(p, 'DIRECTORY_ENTRY_EXPORT', None); have[f.name.lower()] = {x for s in (e.symbols if e else []) for x in (s.name, s.ordinal)}
    for k, p in pes.items():
        for d in p.DIRECTORY_ENTRY_IMPORT:
            n = d.dll.decode().lower()
            if n == 'granny.dll': print(f'{k}: {len(d.imports)} names of granny.dll, a library of a third party that is not built here'); continue
            if n not in have:
                if n not in SYSTEM or not (win / n).exists(): bad.append(f'{k}: imports from {n}, which nobody provides'); continue
                have[n] = {x for s in pefile.PE(str(win / n)).DIRECTORY_ENTRY_EXPORT.symbols for x in (s.name, s.ordinal)}
            bad += [f'{k}: {n} does not export {i.name or i.ordinal}' for i in d.imports if (i.name or i.ordinal) not in have[n]]
    print(f'imports of {len(pes)} modules: ' + ('all resolved' if not bad else f'{len(bad)} NOT RESOLVED'), *bad[:40], sep='\n    ' if bad else ''); return bad


def main(a):
    get = lambda o, d: a.pop(a.index(o) + 1) if o in a else d
    nd = get('--near', ROOT / 'near'); one = get('--order', None)
    if one: import whole; w = whole.Whole(one); print(json.dumps([u.src for u in w.seq + w.nowhere])); return 0
    cc.check_pins(); t = time.time(); libsrc.OUT = WORK
    if not libsrc.SRC.exists(): libsrc.SRC = lane.MAIN / 'research/sources'
    conf = json.loads(CONF.read_text()); want = [x for x in a if x[0] != '-'] or [*conf, *XIPH]; over = near(nd); force = '--force' in a; bad = 0
    conf, done = build(want, over, force)
    for k in [k for k in conf if k in done]:
        miss, other, f = done[k]; bad += bool(miss) or not f
        print(f"{k:10} {'linked' if f else 'NOT LINKED'}{f' (/force, not usable: {len(miss)} names undefined)' if force and miss else ''}", *miss, sep='\n    ' if miss else '')
        for x in other: print('   ', x[:220])
    for u, ps in over.items(): print('not matched, from the overlay:', u, *(p.name for p, _, _ in ps))
    bad += bool(resolve(conf)); print(f'{time.time() - t:.0f} s'); return int(bool(bad))


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
