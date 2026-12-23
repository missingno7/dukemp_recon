"""What a model of the game must look like, computed from the sections of the .grn file alone: the reference of run.py granny. No line of it follows src/granny.

The file: 64 bytes mark, head, entries; an entry is a tree of numbered nodes {type 0xca5e...., offset of the data, number of nodes below it}. Lists count from 1.
"""
import math, struct, sys
from array import array
AXES = (0, 2, 1)     # skmod.cpp, base_axes: y and z change places


class File:
    def __init__(s, b):
        n = struct.unpack_from('<I', b, 0x44)[0]; e = [struct.unpack_from('<5I', b, 0x60 + 20 * i) for i in range(n)]
        i = next(i for i in range(n) if e[i][0] == 0xca5e0103); s.d = d = b[e[i][2]:e[i + 1][2]]; s.n = [struct.unpack_from('<3I', d, 16 + 12 * k) for k in range(struct.unpack_from('<I', d)[0])]
        s.top = {}; k = 0
        while k < len(s.n): s.top[s.n[k][0] & 0xffff] = k; k += s.n[k][2] + 1
        a = s.n[s.top[0x200]][1]; s.text = [t.decode('latin1') for t in d[a + 8:a + 8 + s.num(a + 4)].split(b'\0')]
        s.objects = [{s.text[s.num(s.at(l))]: s.text[s.num(s.at(s.find(l, 0xf06, 0xf02)) + 4)] for l in s.below(s.find(o, 0xf05))} for o in s.list(0xf03)]
        s.kinds = [s.text[s.num(s.at(o))] for o in s.list(0xf03)]; s.named = [s.name(p) for p in s.list(0xb01)]

    def num(s, a): return struct.unpack_from('<I', s.d, a)[0]
    def at(s, k): return s.n[k][1]
    def size(s, k): return (s.n[k + 1][1] if k + 1 < len(s.n) else len(s.d)) - s.n[k][1]
    def row(s, k, skip=0, code='I'): n = (s.size(k) - skip) // 4; return struct.unpack_from(f'<{n}{code}', s.d, s.at(k) + skip)
    def list(s, t): return s.below(s.top[t])
    def below(s, k):
        e = k + s.n[k][2]; k += 1
        while k <= e: yield k; k += s.n[k][2] + 1

    def find(s, k, *way):
        for t in way: k = next((c for c in s.below(k) if s.n[c][0] & 0xffff == t), None) if k is not None else None
        return k

    def name(s, k):     # of anything that has a list 0f04 of objects
        k = s.find(k, 0xf04); return next((s.objects[i - 1].get('__ObjectName') for i in s.row(k) if s.kinds[i - 1] == '__Standard'), None) if k is not None else None


def rotation(q):
    x, y, z, w = q; n = 2 / (x * x + y * y + z * z + w * w)
    return [1 - n * (y * y + z * z), n * (x * y - z * w), n * (x * z + y * w), n * (x * y + z * w), 1 - n * (x * x + z * z), n * (y * z - x * w), n * (x * z - y * w), n * (y * z + x * w), 1 - n * (x * x + y * y)]


def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def mul(a, b): return [a[r] * b[c] + a[r + 1] * b[c + 3] + a[r + 2] * b[c + 6] for r in (0, 3, 6) for c in range(3)]
def turn(m, v): return [m[r] * v[0] + m[r + 1] * v[1] + m[r + 2] * v[2] for r in (0, 3, 6)]
def add(a, b): return [x + y for x, y in zip(a, b)]


def inverse(m):
    a, b, c, d, e, f, g, h, i = m; t = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g)
    return [x / t for x in (e * i - f * h, c * h - b * i, b * f - c * e, f * g - d * i, a * i - c * g, c * d - a * f, d * h - e * g, b * g - a * h, a * e - b * d)]


def chain(up, m): return mul(up[0], m[0]), add(turn(up[0], m[1]), up[1])       # a place in the space of its parent, into that of the parent
def undo(m): i = inverse(m[0]); return i, [-x for x in turn(i, m[1])]
def swap(v): return [v[i] for i in AXES]
def swap_matrix(m): return [m[AXES[r] * 3 + AXES[c]] for r in range(3) for c in range(3)]


class Model(File):
    def __init__(s, b):
        super().__init__(b); groups = next(s.list(0xe01)); part = list(s.list(0xc01))[s.num(s.at(groups)) - 1]; first = next(s.below(s.find(part, 0xc07)))
        s.bones = [s.named[i - 1] for i in s.row(s.find(first, 0xc02))]; s.parent, s.local = [], []
        for k in s.below(s.find(list(s.list(0x507))[s.num(s.at(first)) - 1], 0x508)):
            v = struct.unpack_from('<16f', s.d, s.at(k) + 4); s.parent.append(s.num(s.at(k))); s.local.append((mul(rotation(v[3:7]), v[7:]), v[:3], v))
        s.rest = s.world(s.local); s.box = [[0.0] * 4 for _ in s.bones]; s.parts, s.shape = [], []; shapes = list(s.list(0x602)); materials = list(s.list(0xd01)); textures = [s.name(k) for k in s.list(0x304)]
        for index, k in enumerate(s.below(s.find(part, 0xc06)) if s.find(part, 0xc06) is not None else []):
            shape = shapes[s.num(s.at(k)) - 1]
            for c in s.below(s.find(k, 0xc09)):                     # radius and half the size of the box of a bone
                v = struct.unpack_from('<7f', s.d, s.at(c) + 4); b = s.box[s.num(s.at(c))]; b[0] = max(b[0], v[0])
                for j in range(3):
                    if v[1 + j] < v[4 + j]: b[1 + j] = max(b[1 + j], abs(v[1 + j]), abs(v[4 + j]))
            if s.find(shape, 0x604) is None: continue              # one model has a shape without points
            points = next(s.below(s.find(shape, 0x604))); triangles = s.row(s.find(shape, 0x901)); w = s.find(shape, 0x702); weights = []
            boxes = [s.num(s.at(c)) for c in s.below(s.find(k, 0xc09))]
            if w is not None:
                r = s.row(w, 12); i = 0; f = s.row(w, 12, 'f')
                while i < len(r): weights.append([(boxes[r[i + 1 + 2 * j]], f[i + 2 + 2 * j]) for j in range(r[i])]); i += 1 + 2 * r[i]
            p, n = s.row(s.find(points, 0x801), 0, 'f'), s.row(s.find(points, 0x802), 0, 'f'); extra = [(s.num(s.at(c)), s.row(c, 4, 'f')) for c in s.below(s.find(points, 0x804))] if s.find(points, 0x804) is not None else []
            for g in s.below(s.find(groups, 0xe07)):
                owner, material = s.row(g)[:2]
                if owner != index: continue
                rows = s.find(g, 0xe06); count, v = s.num(s.at(rows)), s.row(rows, 4); sets = list(s.below(s.find(g, 0xe03))) if s.find(g, 0xe03) is not None else []; column = {}
                for j, c in enumerate(sets):
                    if s.n[c][0] & 0xffff == 0xe04: column[j] = len(column)
                wide = 1 + 3 * len(column); use = s.find(materials[material - 1], 0xd03); use = s.row(use)[:3] if use is not None else None; corners = []
                for t in range(count):
                    r = v[t * wide:(t + 1) * wide]
                    for c in range(3):
                        a, b = triangles[r[0] * 6 + c], triangles[r[0] * 6 + c + 3]; uv = None
                        if use and use[2] in column: width, e = extra[s.num(s.at(sets[use[2]]))]; j = r[1 + len(column) * c + column[use[2]]] * width; uv = e[j:j + min(width, 3)]
                        corners.append((a, p[a * 3:a * 3 + 3], n[b * 3:b * 3 + 3], uv))
                s.parts.append((textures[use[1] - 1] if use else None, corners, weights, boxes, len(p) // 3)); s.shape.append(index)

    def world(s, local):
        out = [None] * len(local)
        def one(i):
            if out[i] is None: out[i] = (local[i][0], list(local[i][1])) if s.parent[i] == i else chain(one(s.parent[i]), local[i])
            return out[i]
        for i in range(len(local)): one(i)
        return out


def curve(degree, knots, values, width, t):
    """a B-spline by its definition (Cox and de Boor); the knots are those of the values, moved by the degree, with the first and the last repeated"""
    k = [knots[0] - 3, knots[0] - 2, knots[0] - 1, *knots, knots[-1], knots[-1]]; n = len(knots); v = [values[max(0, min(n - 1, i - 3)) * width:][:width] for i in range(n + 5)]
    i = 3
    while i < n + 2 and k[i] < t: i += 1                                  # k[i - 1] < t <= k[i]
    def basis(j, p):
        if p == 0: return 1.0 if j == i else 0.0
        a, b = k[j - 1 + p] - k[j - 1], k[j + p] - k[j]
        return ((t - k[j - 1]) / a * basis(j, p - 1) if a else 0.0) + ((k[j + p] - t) / b * basis(j + 1, p - 1) if b else 0.0)
    w = [basis(j, degree) for j in range(i - degree, i + 1)]; return [sum(w[j] * v[i - degree + j][c] for j in range(degree + 1)) for c in range(width)]


class Animation(File):
    def __init__(s, b):
        super().__init__(b); s.tracks = []; s.length = 0                # per track the bone and three curves, or the frames of the one file that has them
        for k in s.below(s.find(next(s.list(0x1205)), 0x1203)):
            who, _, kind = s.row(k)[:3]; a = s.at(k) + 12
            name = s.named[who - 1] if who else None
            if kind == 0: s.tracks.append((name, [struct.unpack_from('<17f', s.d, i) for i in range(a, a + s.size(k) - 12, 68)])); s.length = max(s.length, s.tracks[-1][1][-1][0]); continue
            h = struct.unpack_from('<10I', s.d, a); a += 40; rows = []
            for c in h[3:6]: rows.append(struct.unpack_from(f'<{c}f', s.d, a)); a += 4 * c
            v = []
            for use, width in zip(h[6:9], (3, 4, 9)): c = h[3 + use]; v.append(struct.unpack_from(f'<{c * width}f', s.d, a)); a += 4 * c * width
            s.tracks.append((name, [(h[i], rows[h[6 + i]], v[i]) for i in range(3)]))
            if rows[0]: s.length = max(s.length, rows[0][-1])

    def sample(s, track, t):
        c = s.tracks[track][1]
        if len(c[0]) == 17: f = next((f for f in c if f[0] >= t), c[-1]); return mul(rotation(f[4:8]), f[8:]), f[1:4]
        if not c[0][1] and not c[1][1] and not c[2][1]: return None
        p, q, m = (curve(d, k, v, w, t) if k else z for (d, k, v), w, z in zip(c, (3, 4, 9), ([0] * 3, [0, 0, 0, 1], [1, 0, 0, 0, 1, 0, 0, 0, 1]))); return mul(rotation(q), m), p


def records(b):
    i = 0
    while i + 8 <= len(b):
        n = struct.unpack_from('<I', b, i + 4)[0]
        if i + 8 + n > len(b): return            # the program has stopped in the middle
        yield b[i:i + 4].decode(), b[i + 8:i + 8 + n]; i += 8 + n


def floats(d): a = array('f'); a.frombytes(d); return a
def far(a, b): return max((abs(x - y) for x, y in zip(a, b)), default=0)


def places(d, model):     # position and axes of each bone as the program gave them; the axes are rows of the rotation without the scale
    f = floats(d); return [(f[i:i + 3], f[i + 3:i + 12]) for i in range(0, len(f), 12)]


def skin(model, world, corners, weights, boxes):
    """the corners moved by their bones: place in the pose times inverse of the place at rest"""
    m = {}; out = []
    for j in {b for w in weights for b, _ in w} | set(boxes[:1]): m[j] = chain(world[j], undo(model.rest[j]))
    for a, p, n, _ in corners:
        q, d = [0.0] * 3, [0.0] * 3
        for j, w in weights[a] if weights else [(boxes[0], 1.0)]: q = add(q, [w * x for x in add(turn(m[j][0], p), m[j][1])]); d = add(d, [w * x for x in turn(m[j][0], n)])
        l = math.sqrt(sum(x * x for x in d)); out.append((swap(q), [x / l for x in swap(d)] if l > 1e-6 else None))
    return out


def compare(folder, dump):
    """walks through what tests/granny_dump.cpp wrote; gives numbers for the table and a list of faults"""
    from pathlib import Path
    r = {'models': 0, 'animations': 0, 'parts': 0, 'triangles': 0, 'bones': 0, 'poses': 0, 'tracks without a bone': 0, 'vertex': 0.0, 'normal': 0.0, 'bone place': 0.0, 'axes': 0.0, 'normals of length 0': 0, 'bone states': 0, 'quaternion length': 0.0, 'quaternion turn': 0.0, 'turn and scale': 0.0, 'radius and box': 0.0, 'rays': 0, 'hits': 0, 'rays past an edge': 0, 'hit place': 0.0, 'hit distance': 0.0, 'hit normal': 0.0, 'hanging': 0.0, 'hanging turn': 0.0, 'worn': 0.0, 'turned': 0.0}; bad = []; name = '?'; model = anim = None; names, texts, rows, rest = [], [], [], None
    def fault(x): bad.append(f'{name}: {x}')
    def worst(k, x, limit):
        if x != x or x > r[k]: r[k] = x
        if not x <= limit: fault(f'{k} differs by {x:.4g}')
    where = local = None; worn = []; got = []; size = 1; done = False
    def pose(t):
        for k, i in enumerate(index):
            if k and i is not None and (m := anim.sample(k, t)): local[i] = m
        if anim.tracks and (m := anim.sample(0, t)): root = next(i for i, p in enumerate(model.parent) if p == i); local[root] = chain(model.local[root][:2], m)
    def faces(part, v, n, first):
        texture, corners, weights, boxes, _ = model.parts[part]; tc, ix = rows[part][1:]; world = model.rest if first else where; order = [i + (1, 0, 2)[c] for i in range(0, len(ix), 3) for c in range(3)]   # base_axes is a mirror, so two corners change places
        if len(ix) != len(corners): return fault(f'part {part}: {len(ix)} corners, file {len(corners)}')
        if not first: order, step = order[::7], 7
        else: step = 1
        want = skin(model, world, corners[::step], weights, boxes); w = u = d = 0
        for (p, m), o, c in zip(want, order, corners[::step]):
            i = ix[o] * 3; w = max(w, far(p, v[i:i + 3]))
            if m is None: r['normals of length 0'] += 1; continue      # 0x2a780 divides by 0 there, and so does the original
            l = math.sqrt(sum(x * x for x in n[i:i + 3])) or 1; d = max(d, far(m, [x / l for x in n[i:i + 3]]))
            if first and c[3] and far(c[3], tc[i:i + 3]) > 0: u += 1
        if u: fault(f'part {part}: {u} texture coordinates differ')
        worst('vertex', w / size, 2e-4 if first else 1e-3); worst('normal', d, 2e-3 if first else 2e-2)
    def rays(f):     # all triangles of the model at rest that a ray goes through, in the order of the distance
        o, v = f[:3], f[3:6]; hits = []; close = False
        for corners, weights, boxes, tri in triangles():
            for i, (a, b, c, n) in enumerate(tri):
                e1, e2, s = [y - x for x, y in zip(a, b)], [y - x for x, y in zip(a, c)], [y - x for x, y in zip(a, o)]; h = cross(v, e2); det = dot(e1, h)
                if abs(det) < 1e-9: continue
                q = cross(s, e1); u, w, t = dot(s, h) / det, dot(v, q) / det, dot(q, e2) / det
                if min(u, w, 1 - u - w) < -1e-3 or t < -1e-3 * size: continue
                if min(u, w, 1 - u - w) < 1e-3 or t < 1e-3 * size or abs(det) < 1e-5: close = True; continue
                k = (1 - u - w, u, w); m = [sum(k[j] * n[j][x] for j in range(3)) for x in range(3)] if None not in n else None; l = math.sqrt(dot(m, m)) if m else 0; z = max(range(3), key=lambda j: k[j]); s1 = sorted(k)
                near = weights[corners[i * 3 + z][0]] if weights else [(0, 1.0)];     # 0x2a050 leaves a mesh without weights at bone 0
                best = max(x for _, x in near)
                hits.append((t, [x + y * t for x, y in zip(o, v)], [x / l for x in m] if l > 1e-3 else None, {b for b, x in near if x > best - 1e-5} if s1[2] - s1[1] > 1e-3 else None))
        if close: r['rays past an edge'] += 1; return
        hits.sort(key=lambda h: h[0]); got = [f[i:i + 9] for i in range(6, len(f), 9)]; r['hits'] += len(got)
        if len(got) != len(hits): return fault(f'a ray hits {len(got)} triangles, file {len(hits)}')
        if [g[7] for g in got] != sorted(g[7] for g in got): fault('hits not in order')
        for i, (g, h) in enumerate(zip(got, hits)):
            if g[6] != (i + 1) % 2: fault(f'hit {i}: entering {g[6]}')
            worst('hit distance', abs(g[7] - h[0]) / size, 1e-3)
            if any(abs(h[0] - x[0]) < 1e-3 * size for x in hits if x is not h): continue      # two at one place: either may come first
            worst('hit place', far(g[:3], h[1]) / size, 1e-3)
            if h[2]: worst('hit normal', far(g[3:6], h[2]), 2e-2)
            if h[3] and int(g[8]) not in h[3]: fault(f'hit {i} belongs to bone {g[8]}, file {h[3]}')
    ready = {}
    def triangles():
        if name not in ready:
            ready.clear(); ready[name] = []
            first = {}
            for (_, corners, weights, boxes, _), shape in zip(model.parts, model.shape):
                s = skin(model, model.rest, corners, weights, boxes); ready[name].append((corners, weights, boxes, [(*(s[i + j][0] for j in range(3)), [first.setdefault((shape, corners[i + j][0]), s[i + j][1]) for j in range(3)]) for i in range(0, len(s), 3)]))
        return ready[name]
    for tag, d in records(dump):
        if tag == 'ERRO': fault(d.decode())
        elif tag == 'MODL': name = d.decode(); model = Model((Path(folder) / name).read_bytes()); names, texts, rows, got = [], [], [], []; r['models'] += 1; r['parts'] += len(model.parts); r['triangles'] += sum(len(p[1]) // 3 for p in model.parts); r['bones'] += len(model.bones); anim = None
        elif tag == 'NAME': names.append(d.decode('latin1'))
        elif tag == 'TEXT': texts.append(d.decode('latin1'))
        elif tag == 'FIND' and names.index(names[-1]) != struct.unpack('<i', d)[0]: fault(f'bone {names[-1]} found as {struct.unpack("<i", d)[0]}')
        elif tag == 'PART': rows.append([struct.unpack('<4I', d)])
        elif tag == 'TCOO': rows[-1].append(floats(d))
        elif tag == 'INDX': a = array('H'); a.frombytes(d); rows[-1].append(a)
        elif tag == 'VERT': got.append([floats(d)])
        elif tag == 'NORM': got[-1].append(floats(d))
        elif tag == 'ANIM': name = name.split(' + ')[0] + ' + ' + d.decode(); anim = Animation((Path(folder) / d.decode()).read_bytes()); now = 0.0; r['animations'] += 1; index = [model.bones.index(n) if n in model.bones else None for n, _ in anim.tracks]; r['tracks without a bone'] += index[1:].count(None)
        elif tag == 'LONG' and abs(struct.unpack('<d', d)[0] - anim.length) > 1e-5: fault(f'length {struct.unpack("<d", d)[0]}, file {anim.length}')
        elif tag == 'TIME': last, now = now, now + struct.unpack('<d', d)[0]
        elif tag in ('REST', 'POSE'):
            if tag == 'REST':
                where = model.rest; local = [l[:2] for l in model.local]; size = max(1.0, *(abs(x) for p in model.parts for c in p[1] for x in c[1]), *([] if model.parts else (abs(x) for w in where for x in w[1])))
                if names != [b or '' for b in model.bones]: fault('names of the bones')
            else:
                r['poses'] += 1; pose(last); where = model.world(local)     # the program shows the start of the step
            placed = places(d, model)
            for (p, a), (m, q) in zip(placed, where):
                worst('bone place', far(p, swap(q)) / size, 1e-3); e = mul(a, [a[c * 3 + x] for x in range(3) for c in range(3)]); worst('axes', far(e, (1, 0, 0, 0, 1, 0, 0, 0, 1)), 2e-3)
            bone = 0
        elif tag == 'BONE':                                         # the other members of the state: parent, quaternion, scale, both, radius, box, place and size of the box of the bone
            f = floats(d); m, q = where[bone]; m = swap_matrix(m); q = swap(q); b = model.box[bone]; e = b[1:]; r['bone states'] += 1; up = model.parent[bone]
            if f[0] != (up if up != bone else 0): fault(f'parent of bone {bone} is {f[0]}, file {up}')
            worst('quaternion length', abs(math.sqrt(sum(x * x for x in f[1:5])) - 1), 1e-4); a = placed[bone][1]; worst('quaternion turn', far(rotation(f[1:5]), [a[c * 3 + x] for x in range(3) for c in range(3)]), 1e-4)
            both = mul([a[c * 3 + x] for x in range(3) for c in range(3)], [f[5 + c * 3 + x] for x in range(3) for c in range(3)]); worst('turn and scale', max(far(both, [f[14 + c * 3 + x] for x in range(3) for c in range(3)]), far(both, m)), 1e-3)
            reach = [sum(abs(m[j * 3 + x]) * e[x] for x in range(3)) for j in range(3)]
            worst('radius and box', max(abs(f[23] - max(abs(sum(m[j * 3:j * 3 + 3])) * b[0] for j in range(3))), far(f[24:27], [x - y for x, y in zip(q, reach)]), far(f[27:30], add(q, reach)), far(f[30:33], placed[bone][0]), far(f[33:36], e)) / size, 1e-3); bone += 1
        elif tag == 'RAYS': r['rays'] += 1; rays(floats(d))
        elif tag == 'WORN': worn.append(floats(d))
        elif tag == 'OWNR': worst('worn', far(worn.pop(0), floats(d)) / size, 1e-4)
        elif tag == 'HANG': f = floats(d); worst('hanging', far(f[:3], f[12:15]) / size, 1e-3); worst('hanging turn', far(f[3:12], f[15:24]), 1e-3)
        elif tag == 'TURN': f = floats(d); a, b = f[3:12], f[15:24]; worst('turned', abs(math.acos(max(-1, min(1, (sum(x * y for x, y in zip(a, b)) - 1) / 2))) - 0.5), 1e-2)     # the pose turns it by half a radian
        elif tag == 'BNDS':
            f = floats(d)
            if f[6]: fault(f'{int(f[6])} coordinates that are no numbers')
            if model.parts and max(map(abs, f[:6])) > 40 * size + 100: fault(f'bounds {list(f[:6])}')
            if got:
                if len(got) != len(model.parts) or len(rows) != len(model.parts): fault(f'{len(got)} parts, file {len(model.parts)}')
                else:
                    for i, (v, n) in enumerate(got):
                        if anim is None and (t := model.parts[i][0]) and texts[rows[i][0][0]] != t: fault(f'part {i}: texture {texts[rows[i][0][0]]}, file {t}')
                        if anim is None and rows[i][0][2:] != (3, len(model.parts[i][1]) // 3) : fault(f'part {i}: head {rows[i][0]}, file {len(model.parts[i][1]) // 3} triangles')
                        faces(i, v, n, anim is None)
                got = []
        elif tag == 'OVER':
            pose(now)       # the last step; a bone that the next animation does not move stays where this one left it
            if struct.unpack('<i', d)[0] != 1: fault('has not expired at its end')
        elif tag == 'LEFT': r['blocks left'] = struct.unpack('<q', d)[0]
        elif tag == 'DONE': done = True
    if not done: fault('the program stopped here')
    return r, bad


def unpack(data, folder):
    """all .grn files of the archives; no name stands in two of them"""
    import zipfile
    names = []
    for a in sorted((data / 'duke/base').glob('*.zipfs')):
        z = zipfile.ZipFile(a)
        for i in z.infolist():
            if i.filename.lower().endswith('.grn'):
                n = i.filename.lower().lstrip('/'); p = folder / n; names.append(n); b = z.read(i)
                if not p.exists() or p.read_bytes() != b: p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(b)
    return names


def one(job):
    import os, subprocess
    exe, folder, out, commands, guard = job
    c = subprocess.run([exe, out], cwd=folder, input=commands, text=True, capture_output=True, env={**os.environ, 'GRANNY_GUARD': str(guard)}, timeout=900); b = open(out, 'rb').read()
    r, bad = compare(folder, b) if guard == 205 else ({}, []); return r, bad + ([f'exit code {c.returncode}: {c.stderr[:900]}'] if c.returncode else []), hash_of(b)


def hash_of(b): import hashlib; return hashlib.sha256(b).hexdigest()


def run(exe, data, work, workers=6):
    """every model, and every animation on the model that shares most bones with it; twice, with new memory full of two different bytes"""
    from concurrent.futures import ProcessPoolExecutor
    folder = work / 'files'; names = unpack(data, folder); bones, tracks = {}, {}
    for n in names:
        b = (folder / n).read_bytes(); m = Model(b); a = Animation(b)
        bones[n] = (set(m.bones), bool(m.parts))
        if a.length > 0: tracks[n] = {t for t, _ in a.tracks}
    play = {n: [] for n in names}
    for a, t in tracks.items(): play[max((n for n in names if bones[n][1]), key=lambda n: (len(t & bones[n][0]), n.rsplit('/', 1)[0] == a.rsplit('/', 1)[0], n))].append(a)
    jobs = [[0, []] for _ in range(workers)]
    for n in sorted(names, key=lambda n: -len(play[n])): j = min(jobs, key=lambda j: j[0]); j[0] += 1 + 3 * len(play[n]); j[1] += [f'M {n}'] + [f'A {a}' for a in play[n]]
    jobs = [(str(exe), str(folder), str(work / f'dump{i}_{g}.bin'), '\n'.join(j[1]) + '\n', g) for g in (205, 0) for i, j in enumerate(jobs)]; total, bad = {}, []
    with ProcessPoolExecutor(workers) as ex: res = list(ex.map(one, jobs))
    for r, b, _ in res:
        bad += b
        for k, v in r.items(): total[k] = max(total[k], v) if isinstance(v, float) and k in total else total.get(k, 0) + v
    if total['models'] != len(names): bad.append(f'{total["models"]} of {len(names)} models')
    return total, bad, [i for i in range(workers) if res[i][2] != res[i + workers][2]]


if __name__ == '__main__':
    from pathlib import Path
    t, b, d = run(*(Path(x).resolve() for x in sys.argv[1:4])); print(', '.join(f'{k} {v:.2g}' if isinstance(v, float) else f'{k} {v}' for k, v in t.items()), f'{len(b)} faults', *sorted(b, key=lambda x: 'exit code' not in x)[:400], sep='\n')
    if d: print('the results depend on what new memory holds, parts', d)
    sys.exit(bool(b or d))
