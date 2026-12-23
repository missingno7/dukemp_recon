"""Data of a module by translation unit: what each registered unit contributes to .data and .rdata of the original, and what nobody explains.

  python -I tools/datamap.py [-v] [-g] [-u UNIT] [MODULE]        default duke_base, a few seconds (objects from the cache of tools/lane.py)

LINK puts the sections of one object together: first its own .data (.rdata), then the COMDATs it is the first to use (strings, constants, vtables). So the order of the
ranges is the link order of the objects. How a unit's own section is placed:
  proven   relocations of STRICT functions, registered names, pointers inside placed data, or the first COMDAT of the object, which stands directly behind it
  order    nobody refers to it: a free place with the same contents between its neighbours in .text (marked ~; a plan, not a proof)
State:  EQUAL every byte equal, every pointer leads to the same contents | PART equal except for the leading pointers of the headers: the unit shares its original object
with the unit before it | differs first offset, ours | original. "whole": own section and COMDATs leave no hole before the next unit.
Default: one line for every unit that is not whole. -v all units, -u one unit, -g the unexplained ranges with their contents.
"""
import bisect, json, struct, sys
from collections import Counter, defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import ROOT, mod
from match import functions, known, referers, settle

SECS = ('.data', '.rdata')
def kind(q): return q.name.split('$')[0] if q.name.split('$')[0] in SECS and not q.chars & 0x80 else None
def comdat(q): return bool(q.chars & 0x1000)


class Unit:
    def __init__(s, u, o): s.name, s.src, s.obj, s.votes, s.base, s.bad, s.text, s.by, s.at = Path(u['src']).stem, u['src'], o, defaultdict(Counter), {}, {}, [], {}, None
    def sec(s, i): return s.obj.sections[i - 1]
    def own(s, n): return next((q for q in s.obj.sections if kind(q) == n and not comdat(q) and q.data), None)


def differences(u, q, b, m, votes=None):
    """[(offset, ours, original)] of section q at address b. votes collects what the pointers say about other sections.
    prism3d.exe has no base relocations: there a word of ours with a relocation counts as a pointer of the original if its value lies in the image. Its target is compared as in the DLLs."""
    out = []; rel = set(m.relocs_in(b, b + len(q.data))) if m.relocs else {b + r.off for r in q.relocs if 0x1000 <= m.u32(b + r.off) - m.base < m.size}; old = m.read(b, len(q.data)); skip = set()
    for r in q.relocs:
        y = u.obj.symbols[r.sym]; skip.update(range(r.off, r.off + 4))
        if b + r.off not in rel: out.append((r.off, y.name[:40], f'{m.u32(b + r.off):#x}')); continue
        t = m.u32(b + r.off) - m.base - struct.unpack_from('<I', q.data, r.off)[0]; k = known(m.key).get(y.name)
        if k and k[0] != t and y.type != 0x20: out.append((r.off, f'{y.name[:40]} at {k[0]:#x}', f'{t:#x}'))
        if y.section > 0 and kind(z := u.sec(y.section)):
            if comdat(z) and not z.relocs and m.read(t - y.value, len(z.data)) != z.data: out.append((r.off, y.name[:40], repr(m.read(t, 24).split(b'\0')[0])))
            elif votes is not None: votes.append((y.section, t - y.value))
    out += [(a, q.data[a:a + 8].hex(), old[a:a + 8].hex()) for a in range(len(q.data)) if a not in skip and q.data[a] != old[a:a + 1][0]]
    out += [(r - b, 'no pointer', f'{m.u32(r):#x}') for r in rel if r - b not in skip]
    return sorted(out)


def put(u, i, m):
    """place section i and all sections its pointers lead to"""
    todo = [i]
    while todo:
        i = todo.pop()
        if i in u.base or not kind(u.sec(i)): continue
        v = []; u.base[i] = b = u.votes[i].most_common(1)[0][0]; u.bad[i] = differences(u, u.sec(i), b, m, v)
        for j, a in v: u.votes[j][a] += 1; todo.append(j)


def load(key):
    import lane
    m = mod(key); us = [u for p in sorted((ROOT / 'config').glob('units*.json')) for u in json.loads(p.read_text())['units'] if u['module'] == key]
    units = [Unit(u, o) for u, o in zip(us, lane.cached_build(us))]; by = {u.src: u for u in units}
    fns = settle([f for u in units for f in functions(u.obj, key, u.src)]); alone = defaultdict(set); own = defaultdict(list)
    for f in fns:
        if f.state == 'STRICT': alone[f.rva].add(f.name.split('|')[-1])
    plain = {u.src for u in units if not any(comdat(q) for q in u.obj.sections if q.name.startswith('.text'))}      # compiled without function level linking (cpuid, -Od)
    for f in fns:                                                                      # functions only this unit can have: neither inline nor folded
        if f.state == 'STRICT' and ((by[f.unit].sec(f.sec).comdat or (0,))[0] == 1 or f.unit in plain) and (len(alone[f.rva]) == 1 or '_$E' in f.name): own[f.unit].append(f.rva)
    for u in units: t = sorted(own[u.src]); u.at = t[len(t) // 2] if t else None
    for f in fns:
        if f.state != 'STRICT': continue
        u = by[f.unit]; u.text.append(f.rva)
        for off, y, t in f.relocs:
            if t == 6 and y.section > 0 and kind(u.sec(y.section)): u.votes[y.section][m.u32(f.rva + off) - struct.unpack_from('<I', f.data, off)[0] - m.base - y.value] += 1
    for u in units:
        for y in u.obj.symbols.values():
            if y.section > 0 and y.cls == 2 and y.name in known(key) and kind(u.sec(y.section)): u.votes[y.section][known(key)[y.name][0] - y.value] += 1
        for i in list(u.votes): put(u, i, m)
        for n in SECS:                                                                 # a section that nothing refers to: directly before the first COMDAT of the object
            q = u.own(n); z = q and next((x for x in u.obj.sections[q.index:] if comdat(x) and kind(x) == n), None)
            if q and q.index not in u.base and z and z.index in u.base:
                for a in range(u.base[z.index] - len(q.data), u.base[z.index] - len(q.data) - 8, -1):
                    if a % 4 == 0 and any(q.data) and not differences(u, q, a, m): u.votes[q.index][a] += 1; put(u, q.index, m); break
    m.fns = fns; return m, units


def holes(m, n, units):
    va, vs, rs = m.sections[n]; end = va + min(vs, rs); x = va; out = []
    for lo, hi in sorted((b, b + len(u.sec(i).data)) for u in units for i, b in u.base.items() if m.section_of(b) == n) + [(end, end)]:
        while x < lo and x % 4 and not m.img[x]: x += 1
        if lo > x and any(m.read(x, lo - x)): out.append((x, lo))
        x = max(x, hi)
    return out, end


def by_order(m, n, units):
    """units without an anchor: the largest number of them that fits, in the order of their code, into the free places with their contents between two placed neighbours"""
    seq = [x[2] for x in sorted((u.at, i, u) for i, u in enumerate(units) if u.at and u.own(n))]; free, _ = holes(m, n, units); lo, k = 0, 0
    while k < len(seq):
        if (b := seq[k].base.get(seq[k].own(n).index)) is not None: lo = max(lo, b); k += 1; continue
        j = next((j for j in range(k, len(seq)) if seq[j].base.get(seq[j].own(n).index, 0) > lo), len(seq)); hi = seq[j].base[seq[j].own(n).index] if j < len(seq) else 1 << 32
        best = {0: (lo, ())}                                                          # number placed -> (end of the last one, placements)
        for u in seq[k:j]:
            q = u.own(n)
            if q.index in u.base: continue
            fit = [a for c, d in free for a in range(max(c, lo) + -max(c, lo) % 4, min(d, hi) - len(q.data) + 1, 4) if not differences(u, q, a, m)]
            for c, (e, w) in sorted(best.items(), reverse=True):
                a = next((a for a in fit if a >= e), None)
                if a is not None and (c + 1 not in best or a + len(q.data) < best[c + 1][0]): best[c + 1] = a + len(q.data), w + ((u, a),)
        for u, a in best[max(best)][1]: i = u.own(n).index; u.votes[i][a] += 1; put(u, i, m); u.by[i] = '~'
        k = j


def show(m, a, b, most=10):
    """the contents of a range, short"""
    out = []; x = a; rel = set(m.relocs_in(a, b))
    def text(r): s = m.read(r, 60).split(b'\0')[0]; return s.decode() if len(s) > 2 and s.isascii() and s.decode().isprintable() else None
    while x < b and len(out) < most:
        if x in rel: t = m.u32(x) - m.base; out.append(f'-> {text(t)!r}' if text(t) and not m.in_text(t) else f'-> {t:#x}'); x += 4
        elif text(x): out.append(repr(text(x)[:40])); x = m.img.index(b'\0', x) + 1; x += -x % 4
        elif x % 4: x += 1
        else: v = m.u32(x); f = struct.unpack('<f', struct.pack('<I', v))[0]; out.append(f'{f:.6g}f' if 1e-6 < abs(f) < 1e9 else hex(v)); x += 4
    return ' '.join(out) + (' ...' if x < b else '')


def main(a):
    one = a[a.index('-u') + 1] if '-u' in a else None; key = next((x for x in a if x[0] != '-' and x != one), 'duke_base'); m, units = load(key); ref = sorted(referers(key))
    for n in SECS:
        by_order(m, n, units); hs, end = holes(m, n, units); own = [u for u in units if u.own(n)]; heads = sorted(((u.base[u.own(n).index], u, u.own(n)) for u in own if u.own(n).index in u.base), key=lambda x: x[0]); c = Counter(); lines = []
        for k, (b, u, q) in enumerate(heads):
            i = q.index; nx = heads[k + 1][0] if k + 1 < len(heads) else end; gap = sum(min(d, nx) - max(c_, b) for c_, d in hs if d > b and c_ < nx); bad = u.bad[i]; lead = 0; rel = {r.off for r in q.relocs}
            while lead in rel: lead += 4
            st = 'EQUAL' if not bad else 'PART' if bad[-1][0] < lead and (bad[0][0] == 0 or len(bad) > 1) else 'differs'; c[st] += 1; c['whole'] += st == 'EQUAL' and not gap; c['order'] += i in u.by
            if one != u.name if one else '-v' not in a and st == 'EQUAL' and not gap: continue
            what = ' whole' if st == 'EQUAL' and not gap else f' {len(bad)}: +{bad[0][0]:#x} {bad[0][1]} | {bad[0][2]}' if st == 'differs' else ''; votes = f'; other anchors {", ".join(f"{x:#x} ({y})" for x, y in u.votes[i].most_common(3)[1:])}' if len(u.votes[i]) > 1 else ''
            lines.append(f"  {u.by.get(i, ' ')}{b:#x}-{b + len(q.data):#x} {u.name:<28} {f'text {u.at:#x}' if u.at else '':<14} {st}{what}{f'; {gap} bytes unexplained up to {nx:#x}' if gap else ''}{votes}")
        va = m.sections[n][0]; print(f"{key} {n} {va:#x}-{end:#x}: {len(own)} units have own data, {len(heads)} placed ({c['order']} only by order), {c['EQUAL']} equal, {c['PART']} part of the object before, {c['whole']} whole; {sum(d - x for x, d in hs)} of {end - va} bytes unexplained in {len(hs)} ranges")
        print('\n'.join(lines)); print('  unplaced:', ' '.join(u.name for u in own if u.own(n).index not in u.base) or 'none')
        if '-g' in a:
            for x, d in hs: print(f'  {x:#x}-{d:#x} {d - x:5} bytes, {bisect.bisect_left(ref, d) - bisect.bisect_left(ref, x):3} referenced  {show(m, x, d)}')
    return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
