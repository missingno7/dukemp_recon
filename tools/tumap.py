"""Translation-unit segmentation. Regenerates db/tus.json from db/functions.json.   python -I tools/tumap.py [-v] [module ...]

LINK lays every section out in object order: .text, .rdata, .data, .bss, .CRT$XCU. Inside one object the own .data/.rdata section comes
first, then the COMDATs (string literals, float constants, vtables) in order of first use. A COMDAT is kept in the first object that
uses it. Hence p(d) = lowest function referencing data item d is monotone over d at object granularity, and a text position can be an
object boundary only if every data section can be split at the same place ("consistent cut"). Evidence that a consistent cut is a
boundary: static initialiser stubs open the object; own (non-string) data after string literals; a change of class (vtable) spans.
Object counts of the Rich record bound the result. Ground truth: pmd.dll CodeView module contributions.
"""
import bisect, collections, json, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import FIRST_PARTY, MODULES, ROOT
from libident import BUILD, DB, image
import census

RICH = {'prism3d': 65, 'p3shared': 115, 'duke_base': 318, 'client': 4, 'ds8': 2, 'dx8': 2, 'gl': 3, 'input': 2, 'loaders': 14, 'pmd': 5, 'psm': 5, 'skmod': 2}
FAR = 60    # functions: further from the monotone trend than this = global variable used early/late, not an object-private item


def lis(p):
    """indices of a longest non-decreasing subsequence"""
    tail, idx, prev = [], [], [0] * len(p)
    for i, v in enumerate(p):
        k = bisect.bisect_right(tail, v)
        prev[i] = idx[k - 1] if k else -1
        if k == len(tail): tail.append(v); idx.append(i)
        else: tail[k] = v; idx[k] = i
    out = []; i = idx[-1] if idx else -1
    while i >= 0: out.append(i); i = prev[i]
    return out[::-1]


class TU:
    def __init__(s, key):
        s.key = key; m = s.m = image(key)
        s.R = [r for r in census.functions(key) if 'lib' not in r and r['kind'] not in ('eh_funclet', 'eh_handler', 'import_thunk')]
        s.rva = [int(r['rva'], 16) for r in s.R]; s.str = {}
        for a, t in census.Census(key).strings().items():     # every address inside an ASCII literal (inlined copies read tails)
            if all(c in '\t\n\r' or ' ' <= c <= '~' for c in t): s.str.update(dict.fromkeys(range(a, a + len(t) + 1), a))
        P = collections.defaultdict(set)
        for i, r in enumerate(s.R):
            for g in r.get('globals', []) + r.get('strings', []): P[int(g, 16)].add(i)
        s.ref = P; s.common = None
        dataref = {m.u32(r) - m.base for r in m.relocs if not m.in_text(r)}
        if not m.relocs:
            for n in ('.rdata', '.data'):
                va, vs, rs = m.sections[n]; dataref |= {m.u32(a) - m.base for a in range(va, va + min(vs, rs) - 3, 4)}
        va, vs, rs = m.sections['.data']; pe = next(x for x in m.pe.sections if x.Name.startswith(b'.data'))
        s.bss = va + rs if vs > rs else va + vs     # approximation: the initialised tail is zero filled up to the file alignment
        z = s.bss
        while z > va and m.img[z - 1] == 0: z -= 1
        s.bss = z
        s.sec = {'.rdata': [], '.data': [], '.bss': []}
        for a in sorted(P):
            n = m.section_of(a)
            if n == '.data' and a >= z: n = '.bss'
            if n in s.sec and not (a in s.str and a in dataref): s.sec[n].append((a, min(P[a]), P[a]))
        s.vt(); s.edges(); s.exports()

    def edges(s):
        """cross[x] = private ties (single-caller calls, own static tables naming a function) that a boundary before x would cut"""
        m = s.m; N = len(s.R); d = [0] * (N + 2); ix = {a: i for i, a in enumerate(s.rva)}; E = []
        for i, r in enumerate(s.R):
            for c in r.get('callees', []):
                j = ix.get(int(c, 16))
                if j is not None and abs(i - j) <= FAR and s.R[j].get('callers') == 1 and 'exports' not in s.R[j]: E.append((i, j))
        own = [(a, r) for a, _, r in s.sec['.data'] if a not in s.str]
        for q, (a, rs) in enumerate(own):
            e = min(own[q + 1][0] if q + 1 < len(own) else a + 64, a + 1024)
            for x in range(a, e - 3, 4):
                j = ix.get(m.u32(x) - m.base) if not m.relocs or m.relocs_in(x, x + 1) else None
                if j is not None: E += [(i, j) for i in rs if abs(i - j) <= FAR]
        for i, j in E: d[min(i, j) + 1] += 1; d[max(i, j) + 1] -= 1
        s.cross = [0] * (N + 1); c = 0
        for x in range(N + 1): c += d[x]; s.cross[x] = c

    def exports(s):
        """class (mangled) or name prefix of exported functions: a hint, and a boundary hypothesis where it changes"""
        s.tok = []
        for r in s.R:
            t = None
            for n in r.get('exports', []):
                m2 = re.match(r'\?\?(?:[0-9A-Z]|_[0-9A-Z])([a-z]\w*)@@', n) or re.match(r'\?\w+@([a-z]\w*)@@', n)
                t = t or (m2[1] if m2 else n.lstrip('?').split('@')[0].split('_')[0])
            s.tok.append(t)

    def vt(s):
        """vtables: runs of function pointers in .rdata starting at a code-referenced address; span of functions owned by one vtable only"""
        m = s.m; ix = {a: i for i, a in enumerate(s.rva)}; refs = [a for a, _, _ in s.sec['.rdata']]; T = {}; use = collections.Counter()
        for q, a in enumerate(refs):
            e = refs[q + 1] if q + 1 < len(refs) else a + 4000; l = []; x = a
            while x < e and x + 4 <= m.size and (v := m.u32(x) - m.base) in ix or x < e and m.in_text(m.u32(x) - m.base): l.append(ix.get(v)); x += 4
            if len(l) >= 1: T[a] = [i for i in l if i is not None]; use.update(set(T[a]))
        s.vtables = T; s.spans = []
        for a, l in T.items():
            own = sorted(i for i in l if use[i] == 1)
            # the class' own overriders form the densest run
            if len(own) >= 2:
                best = max(([j for j in own if o <= j <= o + FAR] for o in own), key=len)
                if len(best) >= 2: s.spans.append((best[0], best[-1], a))

    def cuts(s):
        """consistent boundaries: ok[x] = every section has a split q with all items before q used before function x and after q used at/after x.
        COMDATs (strings, .rdata constants) belong to their first user; own data of an object only has to be used by it at all."""
        N = len(s.R); s.viol = [0] * (N + 1); s.S = {}; s.out = {}
        for n, it in s.sec.items():
            own = lambda a: n == '.bss' or n == '.data' and a not in s.str
            if n == '.bss' and it:      # uninitialised external data are COMMON symbols, laid out behind all objects in another order
                p = [i for _, i, _ in it]; inl = set(lis(p)); best = v = c = 0
                for q in range(len(p)):
                    v += 1 if q in inl or q and abs(p[q] - p[q - 1]) < 4 else -1.5
                    if v > best: best, c = v, q + 1
                s.common = it[c][0] if c < len(it) else None; it = it[:c]
            p = [i for _, i, _ in it]; L = lis(p); keep = []
            for q in range(len(p)):
                k = bisect.bisect_left(L, q); lo = p[L[k - 1]] if k else 0; hi = p[L[k]] if k < len(L) else N
                if lo - FAR <= p[q] <= hi + FAR or own(it[q][0]) and any(lo - 5 <= r <= hi + 5 for r in it[q][2]): keep.append(it[q])
            s.out[n] = len(it) - len(keep); M = len(keep); A = [a for a, _, _ in keep]
            pre = [0] * (M + 1); suf = [N] * (M + 1)
            for q, (a, lo, r) in enumerate(keep): pre[q + 1] = max(pre[q], lo + 1)
            for q in range(M - 1, -1, -1): suf[q] = min(suf[q + 1], max(keep[q][2]) if own(A[q]) else keep[q][1])
            good = {x for q in range(M + 1) for x in range(pre[q], suf[q] + 1)}
            for x in range(N + 1): s.viol[x] += x not in good
            s.S[n] = (A, pre, suf)
        s.ok = [x for x in range(1, N) if not s.viol[x]]; return s.ok

    def choose(s):
        """boundaries with evidence. Proven-type evidence: own .data following string literals (one boundary inside the zone it allows)."""
        N = len(s.R); s.cuts(); ok = set(s.ok); INI = ('static_init', 'static_init_body', 'atexit_stub')
        init = [r['kind'] in INI for r in s.R]
        inspan = [0] * (N + 1); vb = {}
        for a, b, v in s.spans:
            for x in range(a + 1, b + 1): inspan[x] += 1
        def quality(x):
            q = 0.0
            if init[x] and not init[x - 1]: q += 4
            if init[x] and init[x - 1]: q -= 4
            if s.R[x]['kind'] == 'static_init_body': q -= 6
            return q - 3 * min(inspan[x], 2) - 2 * min(s.cross[x], 4)
        A, pre, suf = s.S['.data']; zones = []; s.badzones = 0
        for q in range(1, len(A)):
            if A[q - 1] in s.str and A[q] not in s.str:
                z = [x for x in range(max(pre[q], 1), suf[q] + 1) if x in ok]
                if z: zones.append((z, A[q]))
                else: s.badzones += 1
        res = {}
        for z, a in zones:
            x = max(z, key=lambda x: (quality(x), x)); res[x] = dict(ev=['own_data_after_strings'], zone=[z[0], z[-1]], data=a)
            if init[x] and not init[x - 1]: res[x]['ev'].append('static_init_opens')
        cov = sorted(res)
        for x in s.ok:
            if init[x] and not init[x - 1] and x not in res and s.R[x]['kind'] == 'static_init' and inspan[x] == 0 and not any(r['zone'][0] <= x <= r['zone'][1] for r in res.values()):
                res[x] = dict(ev=['static_init_opens'], zone=[x, x])
        def between(units, tag):      # units (first, last, label), consecutive and disjoint: a boundary somewhere between, if consistent
            units = sorted(units)
            for (a, b, l), (c, d, k) in zip(units, units[1:]):
                if b >= c or l == k or any(b < x <= c for x in res): continue
                z = [x for x in range(b + 1, c + 1) if x in ok and not inspan[x]]
                if z: x = max(z, key=lambda x: (quality(x), x)); res[x] = dict(ev=[tag], zone=[z[0], z[-1]])
        U = []      # overlapping class spans: several classes implemented in one object
        for a, b, v in sorted(s.spans):
            if U and a <= U[-1][1]: U[-1] = (U[-1][0], max(b, U[-1][1]), U[-1][2])
            else: U.append((a, b, v))
        between(U, 'class_change')
        T = []
        for i, t in enumerate(s.tok):
            if t is None: continue
            if T and T[-1][2] == t: T[-1] = (T[-1][0], i, t)
            else: T.append((i, i, t))
        s.exportcuts = len(res); between([t for t in T if t[1] > t[0]], 'export_class_change'); s.exportcuts = len(res) - s.exportcuts
        s.chosen = dict(sorted(res.items())); return s.chosen

    def rows(s):
        ch = s.chosen; B = [0, *ch, len(s.R)]; out = []
        for n, (a, b) in enumerate(zip(B, B[1:])):
            R = s.R[a:b]; e = ch.get(a, {}); ev = e.get('ev', ['module_start'])
            z = [s.rva[x] for x in e['zone']] if 'zone' in e else [s.rva[a]] * 2
            conf = 'STRONG' if a == 0 or 'own_data_after_strings' in ev and (z[0] == z[1] or 'static_init_opens' in ev) else \
                'STRONG_ZONE' if 'own_data_after_strings' in ev else 'HYPOTHESIS'
            dr = {}
            for k, (A, pre, suf) in s.S.items():
                l = [x for x in A if all(a <= i < b for i in s.ref[x])]      # items used by this segment only
                if l: dr[k] = [hex(l[0]), hex(l[-1]), len(l)]
            c = collections.Counter(t for t in s.tok[a:b] if t)
            q = dict(m=s.key, tu=n, start=hex(s.rva[a]), end=hex(int(R[-1]['rva'], 16) + R[-1]['size']), funcs=len(R), bytes=sum(r['size'] for r in R),
                     confidence=conf, evidence=ev, start_zone=[hex(z[0]), hex(z[1])], static_inits=sum(r['kind'] == 'static_init' for r in R), private_data=dr,
                     vtables=[hex(v) for x, y, v in s.spans if a <= x and y < b])
            if c: q['export_tokens'] = [t for t, _ in c.most_common(4)]
            out.append(q)
        return out


def truth():
    d = json.loads((ROOT / 'db/pmd_codeview.json').read_text())
    return sorted((min(int(a, 16) for a, n, sec in x['contrib'] if sec == '.text'), Path(x['obj']).stem) for x in d['modules']
                  if x['lib'] is None and isinstance(x['contrib'], list) and any(c[2] == '.text' for c in x['contrib']))


def score(s, ch):
    tr = sorted(({t for t, _ in truth()} | {0x2c80}) - {s.rva[0]})      # pmd_dll.obj (193 contributions, summarised in the CodeView db) starts at 0x2c80
    got = {s.rva[x]: [s.rva[i] for i in v['zone']] for x, v in ch.items()}; inz = lambda t: any(a <= t <= b for a, b in got.values())
    print('   pmd ground truth', [hex(t) for t in tr], 'exact', [hex(t) for t in tr if t in got], 'only inside a zone', [hex(t) for t in tr if t not in got and inz(t)],
          'missed', [hex(t) for t in tr if t not in got and not inz(t)], 'false', [hex(g) for g, (a, b) in got.items() if not any(a <= t <= b for t in tr)], 'true but declared impossible', [hex(t) for t in tr if s.rva.index(t) not in s.ok])


def main():
    keys = [a for a in sys.argv[1:] if a in MODULES] or FIRST_PARTY; rows = []
    for k in keys:
        s = TU(k); ch = s.choose(); N = len(s.R); c = collections.Counter(v['ev'][0] for v in ch.values()); rows += s.rows()
        print(f'{k:10} functions {N:5} consistent cuts {len(s.ok):5}; boundaries {dict(c)} (+{s.badzones} inconsistent transitions) -> {len(ch) + 1} segments, Rich C++ objects {RICH[k]}, class spans {len(s.spans)}, common from {hex(s.common or 0)}, outliers {s.out}')
        if '-v' in sys.argv:
            for x, v in ch.items(): print('   ', hex(s.rva[x]), v['ev'], [hex(s.rva[i]) for i in v['zone']], hex(v.get('data', 0)), s.R[x].get('exports', [''])[0][:60])
        if k == 'pmd': score(s, ch)
    if len(keys) == len(FIRST_PARTY):
        with open(DB / 'tus.json', 'w', newline='\n') as f:
            f.write('{"build": "' + BUILD + '", "note": "tools/tumap.py: inferred object segments of .text in link order. confidence rates the START boundary only: a segment may still hold several objects (compare segments per module with rich_cxx_objects). start_zone = range where the boundary may lie. confidence STRONG | STRONG_ZONE (a boundary is certain by data layout, its exact function is not) | HYPOTHESIS. private_data = first/last/count of data items used by this segment only.",\n"rich_cxx_objects": ' + json.dumps(RICH) + ',\n"tus": [\n')
            f.write(',\n'.join(map(json.dumps, rows)) + '\n]}\n')


if __name__ == '__main__': main()
