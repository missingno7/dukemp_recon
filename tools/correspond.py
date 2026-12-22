"""Function correspondence between two PE images (two builds of a module, or a module and a static copy of it).

  python -I tools/correspond.py A.dll B.dll [--out FILE]      one pair, summary on stdout
  python -I tools/correspond.py --all                         every pair in config/builds.json -> db/correspond_*.json

Classes, per paired function:
  exact            identical bytes
  masked           identical after masking address fields, and every masked target maps consistently
  masked_conflict  identical after masking, but at least one target disagrees with the global target mapping
  structural       code differs; paired by two or more anchors (string, import, constant, callee, caller, address order)
                   plus instruction-sequence similarity, or by identical export name (how='name')
Unpaired functions are listed as only_a / only_b. Function starts come from our own discovery (exports, entry, call
targets, code pointers, 16-byte aligned code after padding), applied identically to both sides. Extents run to the next
start with trailing 90/CC removed, so they include jump tables.
"""
import argparse, bisect, collections, difflib, json, re, struct, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import pelib
import capstone
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
MD.detail = True
MD.skipdata = True
PAD = (0x90, 0xCC)
STR_RE = re.compile(rb'[\t\n\r\x20-\x7e]{4,400}\0')


class Image:
    def __init__(self, path):
        m = self.m = pelib.Module(path)
        self.ta, self.tb = m.text
        self.relset = set(m.relocs)
        self.names = {}
        for _, rva, name in m.exports:
            if name and m.in_text(rva): self.names.setdefault(rva, name)
        self._discover()
        self.funcs = {}
        for i, a in enumerate(self.starts):
            b = self.starts[i + 1] if i + 1 < len(self.starts) else self.tb
            while b > a and m.img[b - 1] in PAD: b -= 1
            if b > a: self.funcs[a] = self._function(a, b)
        self.order = sorted(self.funcs)

    def is_address(self, va):
        return self.m.base + 0x1000 <= va < self.m.base + self.m.size

    def _boundary(self, a):
        p = self.m.img[a - 1] if a > self.ta else 0xCC
        return a == self.ta or a % 16 == 0 or p in PAD or p == 0xC3

    def _discover(self):
        m, img, ta, tb = self.m, self.m.img, self.ta, self.tb
        s = {ta} | set(self.names)
        if ta <= m.entry < tb: s.add(m.entry)

        def pointer(va):
            t = va - m.base
            if ta <= t < tb and t % 16 == 0 and img[t] not in PAD: s.add(t)
        for i in MD.disasm(img[ta:tb], ta):
            if i.id == 0: continue
            if i.bytes[0] == 0xE8 and i.size == 5:
                t = i.operands[0].imm & 0xFFFFFFFF
                if ta <= t < tb and self._boundary(t) and img[t] not in PAD: s.add(t)
            elif i.mnemonic in ('push', 'mov', 'lea'):
                for o in i.operands:
                    if o.type == X86_OP_IMM and self.is_address(o.imm & 0xFFFFFFFF): pointer(o.imm & 0xFFFFFFFF)
        if m.relocs:
            for r in m.relocs:
                if not ta <= r < tb: pointer(m.u32(r))
        else:
            for name, (va, vs, rs) in m.sections.items():
                if name in ('.rdata', '.data'):
                    for off in range(va, va + min(vs, rs) - 3, 4): pointer(m.u32(off))
        for a in range((ta + 15) & ~15, tb, 16):
            if img[a - 1] in PAD and img[a] not in PAD and img[a:a + 2] != b'\0\0':
                k = a - 1
                while img[k] in PAD: k -= 1
                if img[k] == 0xC3 or img[k - 2] == 0xC2 or img[k - 4] in (0xE9, 0xE8) or img[k - 1] in (0xEB, 0xFF) or a - 1 - k >= 2:
                    s.add(a)
        self.starts = sorted(s)

    def describe(self, va):
        """Build-independent part of a referenced address: import name or string content; else its kind."""
        m = self.m
        t = va - m.base
        if t in m.imports: return ('imp',) + m.imports[t], t
        if self.ta <= t < self.tb:
            if m.img[t:t + 2] == b'\xff\x25' and m.u32(t + 2) - m.base in m.imports:
                return ('imp',) + m.imports[m.u32(t + 2) - m.base], t
            return ('code',), t
        if 0 <= t < m.size:
            s = STR_RE.match(m.img, t)
            if s: return ('str', s.group()[:-1].decode('latin1')), t
            return ('data',), t
        return ('out', va), t

    def _function(self, a, b):
        m, img = self.m, self.m.img
        body = img[a:b]
        fields = {}                  # offset of a 4-byte address field -> (invariant, target rva)
        if m.relocs:
            for r in m.relocs_in(a, b - 3): fields[r - a] = self.describe(m.u32(r))
        shape, consts, calls = [], set(), []
        for i in MD.disasm(body, a):
            if i.id == 0:
                shape.append('db'); continue
            off = i.address - a
            branch = i.group(capstone.CS_GRP_CALL) or i.group(capstone.CS_GRP_JUMP)
            sig = [i.mnemonic]
            for o in i.operands:
                if o.type == X86_OP_IMM:
                    v = o.imm & 0xFFFFFFFF
                    if branch:
                        sig.append('L')
                        if not a <= v < b and i.size >= 5:
                            fields[off + i.size - 4] = self.describe(v + m.base)
                            calls.append(v)
                    else:
                        at = off + i.imm_offset
                        if not m.relocs and i.imm_size == 4 and self.is_address(v): fields[at] = self.describe(v)
                        if at in fields: sig.append('A')
                        else:
                            sig.append('i')
                            if v > 0xFF and v < 0xFFFFFF00 and i.mnemonic not in ('sub', 'add'): consts.add(v)
                elif o.type == X86_OP_MEM:
                    at = off + i.disp_offset
                    d = o.mem.disp & 0xFFFFFFFF
                    if not m.relocs and i.disp_size == 4 and self.is_address(d): fields[at] = self.describe(d)
                    sig.append('[A]' if at in fields else '[r%+x]' % o.mem.disp if o.mem.base not in (0, capstone.x86.X86_REG_ESP, capstone.x86.X86_REG_EBP) else '[r]')
                else:
                    sig.append('r')
            shape.append(' '.join(sig))
        masked = bytearray(body)
        for off in fields: masked[off:off + 4] = b'\0\0\0\0'
        refs = [(off,) + fields[off] for off in sorted(fields)]
        return dict(size=b - a, raw=body, shape=shape, consts=consts, refs=refs, calls=calls,
                    key=(bytes(masked), tuple((off, inv) for off, inv, _ in refs)),
                    strings={inv[1] for _, inv, _ in refs if inv[0] == 'str'},
                    imports={inv[1:] for _, inv, _ in refs if inv[0] == 'imp'})


def correspond(A, B, use_names=True):
    fa, fb = A.funcs, B.funcs
    pair, rpair, how = {}, {}, {}
    data_votes = collections.defaultdict(collections.Counter)

    def add(x, y, why):
        if x in pair or y in rpair: return False
        pair[x], rpair[y], how[x] = y, x, why
        return True

    def propagate(queue):
        while queue:
            x = queue.pop()
            y = pair[x]
            if fa[x]['key'] != fb[y]['key']: continue
            for (_, inv, t1), (_, _, t2) in zip(fa[x]['refs'], fb[y]['refs']):
                if inv == ('code',):
                    if t1 in fa and t2 in fb and fa[t1]['key'] == fb[t2]['key'] and add(t1, t2, 'callee'): queue.append(t1)
                else:
                    data_votes[t1][t2] += 1

    groups_a, groups_b = collections.defaultdict(list), collections.defaultdict(list)
    for x in A.order: groups_a[fa[x]['key']].append(x)
    for y in B.order: groups_b[fb[y]['key']].append(y)
    unique = []
    for k, xs in groups_a.items():
        ys = groups_b.get(k, [])
        # a short body is not identity evidence on its own (getters, thunks, stubs repeat)
        if len(xs) == 1 and len(ys) == 1 and len(k[0]) >= 16:
            add(xs[0], ys[0], 'unique'); unique.append(xs[0])
    propagate(unique)

    def neighbours():
        """For each unpaired a: the B interval between the images of its nearest paired neighbours."""
        done = sorted(pair)
        for x in A.order:
            if x in pair: continue
            i = bisect.bisect_left(done, x)
            lo = pair[done[i - 1]] if i else -1
            hi = pair[done[i]] if i < len(done) else 1 << 31
            yield x, lo, hi
    changed = True
    while changed:                                   # identical-key groups resolved by link order
        changed = False
        for x, lo, hi in list(neighbours()):
            ys = [y for y in groups_b.get(fa[x]['key'], []) if y not in rpair and lo < y < hi]
            if ys and lo < hi and add(x, ys[0], 'order'):
                changed = True; propagate([x])

    # structural stage
    callers_a, callers_b = collections.defaultdict(set), collections.defaultdict(set)
    for img, callers in ((A, callers_a), (B, callers_b)):
        for f, v in img.funcs.items():
            for t in v['calls']: callers[t].add(f)
    index = collections.defaultdict(set)
    for y, v in fb.items():
        for s in v['strings']: index[('str', s)].add(y)
        for s in v['imports']: index[('imp', s)].add(y)
        for s in v['consts']: index[('const', s)].add(y)
    nameb = {n: y for y, n in B.names.items() if y in fb}
    if use_names:
        for x, n in A.names.items():
            if x in fa and n in nameb: add(x, nameb[n], 'name')
    for _ in range(4):
        proposals = []
        for x, lo, hi in neighbours():
            v = fa[x]
            mapped_callees = {pair[t] for t in v['calls'] if t in pair}
            mapped_callers = {pair[t] for t in callers_a[x] if t in pair}
            cand = set()
            for s in v['strings']: cand |= index[('str', s)]
            for s in v['consts']:
                if len(index[('const', s)]) <= 8: cand |= index[('const', s)]
            for s in v['imports']:
                if len(index[('imp', s)]) <= 8: cand |= index[('imp', s)]
            for t in mapped_callers: cand |= set(fb[t]['calls'])
            for t in mapped_callees: cand |= callers_b[t]
            i = bisect.bisect_right(B.order, lo)
            cand |= set(B.order[i:bisect.bisect_left(B.order, hi)][:12])
            scored = []
            for y in cand:
                if y not in fb or y in rpair: continue
                w = fb[y]
                if not 0.4 <= (v['size'] + 1) / (w['size'] + 1) <= 2.5: continue
                anchors = [k for k, ok in (
                    ('string', v['strings'] & w['strings']), ('import', v['imports'] & w['imports']),
                    ('const', v['consts'] & w['consts']), ('callee', mapped_callees & set(w['calls'])),
                    ('caller', mapped_callers & callers_b[y]), ('order', lo < y < hi)) if ok]
                if not anchors: continue
                sm = difflib.SequenceMatcher(None, v['shape'], w['shape'], autojunk=False)
                if sm.quick_ratio() < 0.55: continue
                r = sm.ratio()
                tiny = len(v['shape']) < 8
                if (len(anchors) >= 2 and r >= (0.9 if tiny else 0.6)) or (not tiny and r >= 0.92):
                    scored.append((r + 0.08 * len(anchors), r, y, anchors))
            scored.sort(reverse=True)
            if scored and (len(scored) == 1 or scored[0][0] - scored[1][0] >= 0.05):
                proposals.append((scored[0][0], x, scored[0][2], scored[0][1], scored[0][3]))
        n = 0
        for score, x, y, r, anchors in sorted(proposals, reverse=True):
            if add(x, y, '%.2f:%s' % (r, '+'.join(anchors))): n += 1; propagate([x])
        if not n: break

    # classification
    best = {t1: c.most_common(1)[0][0] for t1, c in data_votes.items()}
    rows = []
    for x, y in sorted(pair.items()):
        v, w = fa[x], fb[y]
        bad = []
        if v['key'] == w['key']:
            for (off, inv, t1), (_, _, t2) in zip(v['refs'], w['refs']):
                if inv == ('code',):
                    ok = pair[t1] == t2 if t1 in pair else t2 not in rpair
                else:
                    ok = best.get(t1, t2) == t2
                if not ok: bad.append(off)
            cls = 'masked_conflict' if bad else 'masked'
            if v['raw'] == w['raw'] and not bad: cls = 'exact'
        else:
            cls = 'structural'
        row = dict(a=hex(x), b=hex(y), size_a=v['size'], size_b=w['size'], cls=cls, how=how[x])
        name = A.names.get(x) or B.names.get(y)
        if name: row['name'] = name
        if bad: row['conflicts'] = bad[:4]
        if how[x] == 'order' and v['size'] <= 24: row['ambiguous'] = True   # repeated tiny body placed by link order only
        if cls == 'structural':
            row['similarity'] = round(difflib.SequenceMatcher(None, v['shape'], w['shape'], autojunk=False).ratio(), 3)
            ds = sorted(w['strings'] - v['strings'])[:3]
            if ds: row['new_strings'] = [s[:80] for s in ds]
        rows.append(row)
    return pair, rows


def compare(path_a, path_b):
    A, B = Image(path_a), Image(path_b)
    pair, rows = correspond(A, B)
    # negative feedback on the matcher: repeat without export names and count how often it contradicts them
    blind, _ = correspond(A, B, use_names=False)
    nameb = {n: y for y, n in B.names.items() if y in B.funcs}
    truth = [(x, nameb[n]) for x, n in A.names.items() if x in A.funcs and n in nameb]
    check = dict(common_export_names=len(truth), paired_blind=sum(x in blind for x, _ in truth),
                 agree=sum(blind.get(x) == y for x, y in truth), disagree=sum(x in blind and blind[x] != y for x, y in truth))
    summary = {'ambiguous_tiny': dict(n=sum('ambiguous' in r for r in rows), bytes_a=sum(r['size_a'] for r in rows if 'ambiguous' in r))}
    for c in ('exact', 'masked', 'masked_conflict', 'structural'):
        r = [r for r in rows if r['cls'] == c]
        summary[c] = dict(n=len(r), bytes_a=sum(x['size_a'] for x in r), bytes_b=sum(x['size_b'] for x in r))
    only_a = [dict(a=hex(x), size=A.funcs[x]['size'], **({'name': A.names[x]} if x in A.names else {})) for x in A.order if x not in pair]
    paired_b = set(pair.values())
    only_b = [dict(b=hex(y), size=B.funcs[y]['size'], **({'name': B.names[y]} if y in B.names else {})) for y in B.order if y not in paired_b]
    summary['only_a'] = dict(n=len(only_a), bytes_a=sum(r['size'] for r in only_a))
    summary['only_b'] = dict(n=len(only_b), bytes_b=sum(r['size'] for r in only_b))
    totals = dict(funcs_a=len(A.funcs), bytes_a=sum(f['size'] for f in A.funcs.values()),
                  funcs_b=len(B.funcs), bytes_b=sum(f['size'] for f in B.funcs.values()))
    ea = {n for _, _, n in A.m.exports if n}
    eb = {n for _, _, n in B.m.exports if n}
    ia, ib = set(A.m.imports.values()), set(B.m.imports.values())
    diff = dict(identical_file=A.m.sha256 == B.m.sha256, identical_text=A.m.read(*_text(A)) == B.m.read(*_text(B)),
                exports_added=sorted(eb - ea)[:400], exports_removed=sorted(ea - eb)[:400],
                imports_added=sorted('!'.join(i) for i in ib - ia)[:200], imports_removed=sorted('!'.join(i) for i in ia - ib)[:200])
    census = _census(A, rows)
    return dict(**({'census_a': census} if census else {}), a=_rel(path_a), sha_a=A.m.sha256, b=_rel(path_b), sha_b=B.m.sha256, totals=totals, summary=summary,
                export_name_check=check, diff=diff, pairs=rows, only_a=only_a, only_b=only_b)


def _census(A, rows):
    """When A is a pinned primary module: class of every db/functions.json entry ('other_start' = not a start here)."""
    fj, oj = ROOT / 'db/functions.json', ROOT / 'config/oracles.json'
    if not fj.exists(): return None
    keys = [k for k, m in json.loads(oj.read_text())['primary']['modules'].items() if m['sha256'] == A.m.sha256]
    if not keys: return None
    cls = {int(r['a'], 16): r['cls'] for r in rows}
    out = collections.defaultdict(lambda: [0, 0])
    for f in json.loads(fj.read_text())['functions']:
        if f['m'] != keys[0]: continue
        a = int(f['rva'], 16)
        c = out[cls.get(a, 'unpaired' if a in A.funcs else 'other_start')]
        c[0] += 1; c[1] += f.get('size') or 0
    return {k: dict(n=n, bytes=b) for k, (n, b) in out.items()} or None


def _text(i): return i.ta, i.tb - i.ta


def _rel(p):
    p = Path(p).resolve()
    return p.relative_to(ROOT).as_posix() if p.is_relative_to(ROOT) else p.as_posix()


def write(result, out):
    lists = ('pairs', 'only_a', 'only_b')
    head = json.dumps({k: v for k, v in result.items() if k not in lists}, indent=1)[:-2]
    body = ''.join(',\n "%s": [\n%s\n ]' % (k, ',\n'.join('  ' + json.dumps(r) for r in result[k])) for k in lists)
    Path(out).write_text(head + body + '\n}\n')


def line(label, r):
    s, t = r['summary'], r['totals']
    return '%-28s A %4d/%7d B %4d/%7d | ' % (label, t['funcs_a'], t['bytes_a'], t['funcs_b'], t['bytes_b']) + ' '.join(
        '%s %d/%d' % (k, v['n'], v.get('bytes_a', v.get('bytes_b'))) for k, v in s.items() if k != 'ambiguous_tiny') + ' | names %(agree)d/%(paired_blind)d/%(common_export_names)d' % r['export_name_check']


def run_pair(job):
    label, a, b = job
    r = compare(a, b)
    out = ROOT / 'db' / f'correspond_{label}.json'
    write(r, out)
    return line(label, r)


def jobs():
    cfg = json.loads((ROOT / 'config/builds.json').read_text())
    path = {b['id']: {k: m['path'] for k, m in b['modules'].items()} for b in cfg['builds']}
    out = []
    for p in cfg['pairs']:
        keys = [p['module_a']] if 'module_a' in p else sorted(set(path[p['a']]) & set(path[p['b']]))
        for k in keys:
            kb = p.get('module_b', k)
            label = f"{k}__{p['a']}_{p['b']}" if k == kb else f"{k}_in_{kb}__{p['a']}_{p['b']}"
            out.append((label, str(ROOT / path[p['a']][k]), str(ROOT / path[p['b']][kb])))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('files', nargs='*')
    ap.add_argument('--out')
    ap.add_argument('--all', action='store_true')
    args = ap.parse_args()
    if args.all:
        from concurrent.futures import ProcessPoolExecutor
        with ProcessPoolExecutor(24) as ex:
            for text in ex.map(run_pair, jobs()): print(text)
        return
    if len(args.files) != 2: ap.error('need two PE files or --all')
    r = compare(*args.files)
    if args.out: write(r, args.out)
    print(line(Path(args.files[0]).name, r))


if __name__ == '__main__':
    main()
