"""Which units are identical as a whole: a trial link of all objects of a module, compared by function order, sections and undefined names.

  python -I tools/whole.py [-v] [-u UNIT] [-x] [MODULE]          default duke_base, about 20 seconds (objects from the cache of tools/lane.py)

The objects are linked in the order in which their functions stand in the original, with /force because functions are still open. That is a diagnosis, never a match;
nothing is patched. The map of the linker says which object each function really came from, after COMDATs were merged and identical functions folded.
A unit is identical as a whole if
  text   every original function between its first one and the first one of the next unit is STRICT, stands in this object in the same order, and the linker keeps nothing else of it
  data   its .data and .rdata are EQUAL and whole (tools/datamap.py): own section and the strings behind it, up to the next unit
  bss    every variable of its .bss whose address is known gives the same start of the section
Default: complete units, then for each other unit the first obstacle. -v every obstacle, -u one unit with all its functions, -x the undefined names with what they are.
Kinds of obstacle: open (function without source or not accepted), missing (accepted, but not in this object), order (place in the object), extra (we emit something the original has not),
fold (the linker folds here what stands apart in the original, so inline and non-inline are wrong somewhere), data, bss.
"""
import bisect, re, shutil, struct, subprocess, sys
from collections import Counter, defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, datamap, json, linkdll
from libsrc import linker
from match import census, extents, known
from pelib import PATHS, ROOT, mod

LIBS = {k: c['libs'] for k, c in linkdll.DLLS.items()} | {'duke_base': ['kernel32.lib', 'p3shared', 'pmd'], 'ds8': ['user32.lib', 'p3shared', *(linkdll.DX + x for x in ('dsound.lib', 'dxerr8.lib', 'dxguid.lib')), 'vorbisfile', 'msvcrt.lib', 'kernel32.lib'], 'p3shared': ['kernel32.lib', 'user32.lib', 'winmm.lib'], 'prism3d': ['kernel32.lib', 'user32.lib', 'gdi32.lib', 'winmm.lib', 'advapi32.lib', 'p3shared']}
short = lambda n: n.split('|')[-1]


def increasing(a):
    """indices of a longest increasing subsequence"""
    top, at, prev = [], [], [-1] * len(a)
    for i, x in enumerate(a):
        k = bisect.bisect_left(top, x); prev[i] = at[k - 1] if k else -1
        if k == len(top): top.append(x); at.append(i)
        else: top[k] = x; at[k] = i
    out = set(); i = at[-1] if at else -1
    while i >= 0: out.add(i); i = prev[i]
    return out


class Whole:
    def __init__(s, key):
        s.key, s.m = key, mod(key); m, s.units = datamap.load(key); s.fns = m.fns; s.ext = extents(key)
        s.of = defaultdict(list); s.at, s.any = {}, {}
        for f in s.fns:
            s.of[f.unit].append(f)
            if f.state == 'STRICT': s.at[f.unit, short(f.name)] = f.rva; s.any.setdefault(short(f.name), f.rva)
        s.strict = {f.rva for f in s.fns if f.state == 'STRICT'}; names = defaultdict(set)
        for (u, n), r in s.at.items(): names[r].add(n)
        a = s.anchor = {u.src: u.at for u in s.units}; s.nowhere = [u for u in s.units if a[u.src] is None]; s.seq = sorted((u for u in s.units if a[u.src] is not None), key=lambda u: a[u.src])
        s.cen = census()[key]; s.other = Counter()

    def link(s):
        d = linkdll.OUT / f'whole_{s.key}'; shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True); objs = []
        for i, u in enumerate(s.seq + s.nowhere): objs.append(f'{i:03}_{u.name}.obj'); (d / objs[-1]).write_bytes(u.obj.data)
        libs = [linkdll.implib(x, d) if x in PATHS else x for x in LIBS[s.key]]
        (d / 'link.rsp').write_text('\n'.join([*libs, '/nologo', '/dll', '/machine:I386', '/opt:ref', '/force', f'/out:{s.key}.dll', '/implib:x.lib', f'/map:{s.key}.map', *objs]))
        s.log = subprocess.run([str(linker(cc.TREE)), '@link.rsp'], cwd=d, env=cc.env(d), capture_output=True, text=True, errors='replace', stdin=subprocess.DEVNULL).stdout
        s.undefined = sorted({x[0] or x[1] for x in re.findall(r'unresolved external symbol (?:"[^\n]*" \((\S+)\)|(\S+))', s.log)}); s.twice = sorted(set(re.findall(r'(\S+) already defined in', s.log)))
        g = defaultdict(list)
        for x in re.finditer(r'^\s*0001:([0-9a-f]{8})\s+(\S+)\s+[0-9a-f]{8} (.*)$', (d / f'{s.key}.map').read_text(errors='replace'), re.M):
            o = x[3].split()[-1]; g[int(x[1], 16)].append((x[2], int(o[:3]) if re.match(r'\d{3}_', o) else None))
        s.places = []; lo = 0; ks = sorted(g); firsts = [sorted({i for _, i in g[k] if i is not None}) for k in ks]
        one = [f[0] if len(f) == 1 else None for f in firsts]; nxt = [None] * len(ks); q = len(objs)
        for i in range(len(ks) - 1, -1, -1): nxt[i] = q; q = one[i] if one[i] is not None and one[i] <= q else q
        for i, k in enumerate(ks):                                                  # a folded function lists every object: the real one stands between its neighbours
            c = [x for x in firsts[i] if lo <= x <= nxt[i]]
            if not firsts[i]: continue
            w = c[0] if c else firsts[i][0]; lo = max(lo, w) if c else lo; src = (s.seq + s.nowhere)[w]
            rv = {s.at.get((src.src, n) if j == w else ((s.seq + s.nowhere)[j].src, n), s.any.get(n)) for n, j in g[k] if j is not None} - {None}
            s.places.append((w, min(rv) if rv else None, [n for n, _ in g[k]], rv))

    def ranges(s):
        """cut .text between the anchors of neighbours where the two objects explain most: the addresses each object holds"""
        s.has = {u.src: {f.rva for f in s.of[u.src] if f.state == 'STRICT'} for u in s.units}; ks = sorted(r for r in s.ext if not s.is_thunk(r)); s.range = {}; lo = ks[0]
        for u, v in zip(s.seq, s.seq[1:] + [None]):
            if v is None: hi = 1 << 32
            else:
                mid = [r for r in ks if s.anchor[u.src] < r <= s.anchor[v.src]]; score = lambda i: sum(r in s.has[u.src] for r in mid[:i]) + sum(r in s.has[v.src] for r in mid[i:])
                hi = mid[max(range(len(mid)), key=lambda i: (score(i), i))]                    # what both hold is inline and stands behind the first
            s.range[u.src] = lo, hi; lo = hi

    def text(s):
        """obstacles by unit, from the objects themselves; what the linker folds may come from any of the objects that hold it"""
        out = defaultdict(list); s.ranges(); s.first = {i: s.range[u.src][0] for i, u in enumerate(s.seq)}; s.size = Counter(); s.open = {}; s.fine = Counter(); s.places_ok = 0; st = [s.range[u.src][0] for u in s.seq]
        for r, n in s.ext.items():
            if s.is_thunk(r): continue
            k = bisect.bisect_right(st, r) - 1; s.size[k] += n
            if r not in s.strict:
                if 'lib' in s.cen[r] or s.cen[r]['kind'].startswith('eh_'): s.other[s.cen[r]['kind'] if 'lib' not in s.cen[r] else 'library'] += n; s.size[k] -= n
                else: out[k].append(('open', f'{r:#x} {n} bytes')); s.open[r] = n
            elif r not in s.has[s.seq[k].src]: out[k].append(('missing', f'{r:#x} {n} bytes stands here in the original, we have it in ' + ' '.join(sorted({f.unit.split('/')[-1][:-4] for f in s.fns if f.rva == r and f.state == 'STRICT'})[:4])))
        for i, u in enumerate(s.seq):
            lo, hi = s.range[u.src]; at = [f for f in s.of[u.src] if f.state == 'STRICT' and lo <= f.rva < hi]; a = [f.rva for f in at]; good = increasing(a); seen = {a[k] for k in good}; s.places_ok += len(seen)
            for k, f in enumerate(at):
                if f.rva not in seen: seen.add(f.rva); out[i].append(('order', f'{f.rva:#x} {short(f.name)[:70]}'))
        for p in s.places:
            i = p[0]
            if len(p[3]) > 1: out[i].append(('fold', f'one function here, several in the original: {" ".join(map(hex, sorted(p[3])))} {p[2][0][:50]}'))
            if p[1] is None and i < len(s.seq): out[i].append(('extra', p[2][0][:70]))
        return out

    def is_thunk(s, r): return s.m.read(r, 2) == b'\xff\x25' and s.m.u32(r + 2) - s.m.base in s.m.imports      # not a function that jumps through a pointer of its own (operator delete of p3shared, 0x1000)

    def data(s, out):
        idx = {u.src: i for i, u in enumerate(s.seq)}
        for n in datamap.SECS:
            datamap.by_order(s.m, n, s.units); hs, end = datamap.holes(s.m, n, s.units); own = [u for u in s.seq if u.own(n)]
            heads = sorted(u.base[u.own(n).index] for u in own if u.own(n).index in u.base) + [end]
            for u in own:
                q = u.own(n); i = q.index
                if i not in u.base: out[idx[u.src]].append(('data', f'{n}: {len(q.data)} bytes without a place')); continue
                b = u.base[i]; nx = heads[bisect.bisect_right(heads, b)] if b < heads[-1] else end; gap = sum(min(d, nx) - max(c, b) for c, d in hs if d > b and c < nx)
                if u.bad[i]: x = u.bad[i][0]; out[idx[u.src]].append(('data', f'{n} {b:#x}+{x[0]:#x}: {x[1]} | {x[2]}'))
                elif gap: out[idx[u.src]].append(('data', f'{n}: {gap} bytes unexplained between {b + len(q.data):#x} and {nx:#x}'))
        for u in s.seq:
            v = Counter(); ids = {q.index for q in u.obj.sections if q.chars & 0x80 and not q.chars & 0x1000}
            for y in u.obj.symbols.values():
                if y.section in ids and y.cls == 2 and y.name in known(s.key): v[known(s.key)[y.name][0] - y.value] += 1
            for f in s.of[u.src]:
                if f.state == 'STRICT':
                    for off, y, t in f.relocs:
                        if t == 6 and y.section in ids: v[s.m.u32(f.rva + off) - struct.unpack_from('<I', f.data, off)[0] - s.m.base - y.value & 0xffffffff] += 1
            if len(v) > 1: out[idx[u.src]].append(('bss', f'{sum(v.values())} references give {len(v)} starts: ' + ', '.join(f'{b:#x} ({n})' for b, n in v.most_common(4))))

    def names(s):
        """undefined names by what stands behind them"""
        K = known(s.key); c = defaultdict(list)
        for n in s.undefined:
            r = K[n][0] if n in K else s.any.get(n)
            if r is None: c['no address known'].append((n, None))
            elif not s.m.in_text(r): c['data'].append((n, r))
            elif r in s.strict: c['folded: body accepted under another name, needs its own definition'].append((n, r))
            else: c['open function'].append((n, r))
        return c


def main(a):
    one = a.pop(a.index('-u') + 1) if '-u' in a else None; key = next((x for x in a if x[0] != '-'), 'duke_base'); w = Whole(key); w.link(); out = w.text(); w.data(out); n = len(w.seq)
    if one:
        i = next(i for i, u in enumerate(w.seq) if u.name == one); u = w.seq[i]; lo, hi = w.range[u.src]; print(f'{one}: {lo:#x}..{hi:#x}', *(f'{k}: {t}' for k, t in out[i]), sep='\n  '); print('functions in the order of our object (* inline, - stands in another unit)')
        for f in w.of[u.src]: print(f"  {f.rva or 0:#10x} {'*' if (u.sec(f.sec).comdat or (0,))[0] == 2 else ' '}{' ' if f.rva and lo <= f.rva < hi else '-'} {f.state:<8} {short(f.name)[:90]}")
        return 0
    done = [i for i in range(n) if not out[i] and i in w.first]; total = sum(w.size.values())
    print(f'{key}: {n} units with a place in .text, {len(w.nowhere)} without; {len(done)} identical as a whole, {sum(w.size[i] for i in done)} of {total} bytes of .text')
    print('  complete:', ' '.join(w.seq[i].name for i in done))
    near = [i for i in range(n) if out[i] and not any(k == 'open' for k, _ in out[i])]; print(f'  every function accepted, but something else differs: {len(near)} units, {sum(w.size[i] for i in near)} bytes'); c = Counter()
    for i in range(n):
        if not out[i]: continue
        ks = Counter(k for k, _ in out[i]); c.update(ks.keys()); rank = {'open': 1 if len(ks) > 1 else 0}; o = sorted(out[i], key=lambda x: rank.get(x[0], 0))
        print(f"  {w.first.get(i, 0):#8x} {w.seq[i].name:<30} {' '.join(f'{k} {v}' for k, v in sorted(ks.items())):<34} {o[0][0]}: {o[0][1]}")
        if '-v' in a: print(*(f'             {k}: {t}' for k, t in o[1:]), sep='\n') if o[1:] else None
    print('units with each kind of obstacle:', dict(c)); print(f'open: {len(w.open)} functions, {sum(w.open.values())} bytes; not counted, as the compiler or a library makes them:', ', '.join(f'{k} {v}' for k, v in w.other.items()), 'bytes')
    if w.nowhere: print('  units without a place:', ' '.join(u.name for u in w.nowhere))
    print(f'link: {len(w.undefined)} undefined names, {len(w.twice)} defined twice', *w.twice)
    for k, v in w.names().items():
        print(f'  {k}: {len(v)}')
        if '-x' in a:
            for x, r in sorted(v, key=lambda t: (t[1] or 0, t[0])): print(f'    {r or 0:#10x} {x}')
    return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
