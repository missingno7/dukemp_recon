"""Compare the modules of the standalone build (tools/build.py) with the originals. Reads files only, runs nothing.

  python -I tools/buildcheck.py [-v] [MODULE...]

For each module: exports (names and ordinals), imports (names, order, by ordinal or name), entry point, base, stack, sections, relocations, resources, Rich header, and the bytes that differ in the file.
Bytes alone say little once one function has another size, as everything behind it moves. So also "links": for every accepted function (its bytes are proven by the gate) each address in it is followed
in both files. One place of the original must always become one place of ours, and the other way round (more: a variable or function exists twice, or two became one; constants may, as the linker does not join them);
initial values of variables found that way must be equal, addresses in them followed as well. -v shows all of them.
"""
import bisect, collections, json, re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build, linkdll, match, whole
from pelib import FIRST_PARTY, ROOT, Module, compiled, mod, pefile


def resources(pe):
    return [f"{pefile.RESOURCE_TYPE.get(t.id, t.id)[3:] if t.id in pefile.RESOURCE_TYPE else t.name} {n.name or n.id} (language {l.id}, {l.data.struct.Size} bytes)" for t in getattr(pe, 'DIRECTORY_ENTRY_RESOURCE', type('', (), {'entries': []})).entries for n in t.directory.entries for l in n.directory.entries]


def places(key):
    """{name: [(rva, object)]} of our link map"""
    t = (build.WORK / key / f'{key}.map').read_text(errors='replace'); base = int(re.search(r'Preferred load address is ([0-9a-f]+)', t)[1], 16); out = collections.defaultdict(list)
    for n, a, o in re.findall(r'^ [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) (?:f )?\s*(?:i )?\s*(\S+)\s*$', t, re.M): out[n].append((int(a, 16) - base, o))
    return out


def follow(key, a, b, v):
    w = whole.Whole(key); P = places(key); go, back = collections.defaultdict(set), collections.defaultdict(set); lost = []; seen = 0; why = collections.defaultdict(set); stem = lambda o: re.sub(r'^\d{3}_|\.obj$', '', o.split(':')[-1])
    def pair(x, y, s): go[x].add(y); back[y].add(x); why[x, y].add(s)
    diff = []
    for f in w.fns:
        if f.state != 'STRICT': continue
        n = whole.short(f.name); c = P.get(n) or P.get('_' + n) or []; u = Path(f.unit).stem; at = [r for r, o in c if stem(o) == u] or [r for r, _ in c]
        if not at: lost.append((f.rva, n)); continue
        y = at[0]; pair(f.rva, y, 'itself'); x, z = bytearray(compiled(key, f.rva, len(f.data))[0]), bytearray(b.read(y, len(f.data))); seen += 1
        for off, s, t in f.relocs:
            if t == 7: continue
            p, q = a.u32(f.rva + off), b.u32(y + off)
            if t == 6: p, q = p - a.base, q - b.base
            else: p, q = (f.rva + off + 4 + p) & 0xffffffff, (y + off + 4 + q) & 0xffffffff
            if not (t == 6 and off and (x[off - 1] == 0x3d or off > 1 and x[off - 2] == 0x81 and x[off - 1] >= 0xf8)): pair(p, q, f'{n[:60]}+{off:#x}')          # cmp with an address: the end of an array, not a variable
            x[off:off + 4] = z[off:off + 4] = bytes(4)
        while len(x) and x != z and x[-1] in (0x90, 0xcc) and z[-1] in (0x90, 0xcc): x.pop(); z.pop()
        if x != z: diff.append((f.rva, n))
    bad = [(x, y) for x, y in go.items() if len(y) > 1]; two = [(y, x) for y, x in back.items() if len(x) > 1]
    # initial values: from each variable up to the next known address on either side
    A, B = sorted(go), sorted(back); vals = []; count = 0; ra, rb = set(a.relocs), set(b.relocs); todo = [x for x in A if len(go[x]) == 1]
    def inside(m, r): return any(va <= r < va + max(vs, rs) for n, (va, vs, rs) in m.sections.items() if n not in ('.text', '.rsrc'))
    def end(m, r): return min([d.VirtualAddress for d in m.pe.OPTIONAL_HEADER.DATA_DIRECTORY[:14] if d.VirtualAddress > r] + [m.size])          # tables of the linker are no variables
    done = set()
    while todo:
        x = todo.pop(); y = next(iter(go[x]))
        if x in done or a.in_text(x) or not inside(a, x) or x in a.imports: continue
        done.add(x); i, j = bisect.bisect_right(A, x), bisect.bisect_right(B, y); n = min((A[i] if i < len(A) else x + 4) - x, (B[j] if j < len(B) else y + 4) - y, end(a, x) - x, end(b, y) - y); k = 0; p, q = a.read(x, n), b.read(y, n)
        while k < n:
            s, t = a.u32(x + k) - a.base, b.u32(y + k) - b.base
            if (x + k in ra and y + k in rb) if ra else ((x + k) % 4 == 0 and n - k >= 4 and 0x1000 <= s < a.size and 0x1000 <= t < b.size):          # the program has no relocation table: what looks like an address
                if s not in go: pair(s, t, f'value at {x + k:#x}'); todo.append(s)
                elif t not in go[s]: vals.append((x, y, k, f'points to {s:#x}, ours to {t:#x} instead of {min(go[s]):#x}'))
                k += 4; continue
            if p[k:k + 1] != q[k:k + 1]: vals.append((x, y, k, f'{p[k:k + 4].hex()} against {q[k:k + 4].hex()}')); break
            k += 1
        count += n
    name = {r: n for n, l in P.items() for r, _ in l}; e = lambda y: f'{y:#x} {name.get(y, "?")[:60]}'
    print(f'  links: {seen} accepted functions followed, {len(lost)} not in our file, {len(diff)} with other bytes; {len(go)} places; {len(bad)} became several, {len(two)} of ours stand for several; {count} bytes of initial values, {len(vals)} variables differ')
    lim = 10 ** 9 if v else 12
    for r, n in lost[:lim]: print(f'    not in our file: {r:#x} {n[:90]}')
    for r, n in diff[:lim]: print(f'    other bytes: {r:#x} {n[:90]}')
    for x, y in sorted(bad)[:lim]: print(f'    one place, several of ours: {x:#x} -> ' + ', '.join(f'{e(q)} ({sorted(why[x, q])[0]})' for q in sorted(y)))
    for y, x in sorted(two)[:lim]: print(f'    several places, one of ours: {e(y)} <- ' + ', '.join(f'{q:#x} ({sorted(why[q, y])[0]})' for q in sorted(x)))
    for x, y, k, s in sorted(vals)[:lim]: print(f'    initial value: {x:#x}+{k:#x}, ours {e(y)}: {s}')


def check(key, path, v):
    a, b = mod(key), Module(path, key); o, p = a.pe.OPTIONAL_HEADER, b.pe.OPTIONAL_HEADER; same = lambda x, y: 'same' if x == y else 'DIFFERENT'
    linkdll.compare(key, path)
    x, y = {(r, n) for r, _, n in a.exports}, {(r, n) for r, _, n in b.exports}; miss, extra = {n for _, n in x} - {n for _, n in y}, {n for _, n in y} - {n for _, n in x}
    print(f'  exports: {len(x)}, ours {len(y)}: names and ordinals {same(x, y)}', *(['missing', *sorted(miss)] if miss else []), *(['extra', *sorted(extra)] if extra else []))
    print(f'  base {a.base:#x} {same(a.base, b.base)}, entry point {a.entry:#x}, ours {b.entry:#x}, stack {o.SizeOfStackReserve:#x} {same(o.SizeOfStackReserve, p.SizeOfStackReserve)}, subsystem {o.Subsystem} {same(o.Subsystem, p.Subsystem)}, characteristics {same(a.pe.FILE_HEADER.Characteristics, b.pe.FILE_HEADER.Characteristics)}')
    print('  sections (original / ours): ' + ', '.join(f"{n} {a.sections.get(n, (0, 0))[1]:#x} / {b.sections.get(n, (0, 0))[1]:#x}" for n in {**a.sections, **b.sections}) + f'; relocations {len(a.relocs)} / {len(b.relocs)}')
    r = [z for z in resources(a.pe)]; q = resources(b.pe)
    if r or q: print(f'  resources of the original, missing in ours: {"; ".join(z for z in r if z not in q)}')
    if key in FIRST_PARTY: follow(key, a, b, v)


def main(a):
    v = '-v' in a; conf = json.loads(build.CONF.read_text()); ks = [x for x in a if x[0] != '-'] or [*conf, *build.XIPH]
    for k in ks:
        f = build.GAME / (conf[k]['out'] if k in conf else build.XIPH[k])
        if f.exists(): check(k, f, v)
        else: print(f'{k}: not built')
    return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
