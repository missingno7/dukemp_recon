"""Editor/serialisation properties (evalue_def_t) as class members -> db/evalues.json, one record per line, plus controls.

  python -I tools/evalues.py            write db/evalues.json; print summary and controls
  python -I tools/evalues.py shapes     instruction shapes of the duke_base static initialisers

The records themselves are decoded by evgen.collect() (static image + initialiser stores). Here every record is read a second
time from emulated memory after all initialisers ran (tools/entities.py) and compared; then it is attached to its class through
get_evalue_root() (vtable slot 0), its value offset is checked against constructed objects, and offsets inside engine classes are
translated to the original member names of the CodeView types (db/pmd_types.h).
"""
import collections, json, re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from entities import *
import evgen
F = 'next name name_hash orig type type_flags evalue_size max_table_size offs offs_flags offs_table_size overrides get set remove insert realloc diff_orig constr destr bstore brestore extra'.split()
CB = F[12:22]; ET = evgen.ET
CT = dict(evgen.CT); CT.update({0: 'struct template', 4: 'unsigned int'})     # others: char[evalue_size] or dstring_t
s32 = lambda v: v - (1 << 32) if v >> 31 else v


def codeview():
    """{class: dict(base, size, members {offset: (type, name)}, slots {slot: name})} from the generated header."""
    out = {}; cur = None
    for l in (ROOT / 'db/pmd_types.h').read_text().splitlines():
        x = re.match(r'(?:class|struct) (\w+)(?: : public (\w+))? \{\s+// size (0x[0-9a-f]+)', l)
        if x: cur = out[x[1]] = dict(base=x[2], size=int(x[3], 16), members={}, slots={}); continue
        if l.startswith('}'): cur = None
        if not cur: continue
        x = re.match(r'\s+(?!virtual|static)(.+?)(\w+)((?:\[\d+\])*)( : \d+)?;\s+// (0x[0-9a-f]+)(\.\d+)?$', l)
        if x and not x[4]: cur['members'].setdefault(int(x[5], 16), (x[1].strip() + x[3], x[2]))
        x = re.match(r'\s+virtual .*?(~?\w+)\(.*// vslot (\d+)', l)
        if x: cur['slots'][int(x[2])] = x[1]
    return out


def member(cv, cls, off, size):
    """original member path at an offset of an engine class"""
    c = cls; path = []
    while c in cv:
        if cv[c]['base'] and off < min(cv[c]['members'] or [1 << 30]): c = cv[c]['base']; continue
        k = [o for o in cv[c]['members'] if o <= off]
        if not k: return None
        o = max(k); t, n = cv[c]['members'][o]; path.append(n); e = re.sub(r'\[\d+\]', '', t).strip()
        if off == o and (e not in cv or cv[e]['size'] == size): return '.'.join(path)
        if e in cv and off - o < cv[e]['size'] and not '*' in t: off -= o; c = e; continue
        return None
    return None


def value(b, t, size):
    if t == 2: return b[0]
    if t in (3, 4, 5, 15, 23): return struct.unpack_from('<i', b)[0]
    if t in (6, 7, 8, 12, 14): return [round(x, 5) for x in struct.unpack_from(f'<{size // 4}f', b)]
    return b[:size].split(b'\0')[0].decode('latin1')


def collect(M, cv):
    e = M.e; roots = {k: M.ident(k)[0][0] for k in M.family}; own = {}
    for k in sorted(M.family, key=lambda k: (len(M.anc(k)), k)):
        r = roots[k]; b = M.base.get(k)
        if r and (not b or roots[b] != r): own.setdefault(r, []).append(k)          # class that introduces this list end
    init = {}
    for i, (f, w, c, er) in enumerate(M.init):
        for a, n, v in w: init.setdefault(a, (i, f))
    exp = collections.defaultdict(list)
    for m in e.mods:
        for r, ns in exports_at(m).items(): exp[e.base[m.key] + r] += ns
    out = []; words = {}; seen = set(); rec, _ = evgen.collect(); B = e.base[M.m.key]; lists = []
    for r, ks in own.items():
        L = []; a = r
        while a and a not in seen: L.append(a); seen.add(a); a = e.r32(a)      # ancestors were walked first
        lists.append((ks, L, a))
    for b in sorted(rec):                                                      # records no list end reaches: attach to the list they continue
        if B + b not in seen:
            for ks, L, _ in lists:
                if e.r32(B + b) in L: L.insert(0, B + b); seen.add(B + b)
    for ks, L, up in lists:
        eng = next((M.vname[x][0] for x in [ks[0]] + M.anc(ks[0]) if x in M.vname and M.vname[x][0] in cv), None)
        for i, a in enumerate(reversed(L)):
            w = struct.unpack('<23I', e.uc.mem_read(a, 92)); d = dict(zip(F, w)); m, rv = e.where(a); t = d['type']; sz = d['evalue_size']; words[(m.key, rv)] = w
            fam = next((x[4:-4] for x in (n.split('@')[0] for n in exp[d['get']]) if x.startswith('?me_')), 'struct' if t == 0 else None)
            row = dict(cls=(M.vname.get(ks[0]) or [None])[0], owner=rid(ks[0]), order=i, name=e.cstr(d['name']), addr=f'{m.key}:{rv:#x}', et='ET_' + ET[t], accessor=fam,
                       ctype='dstring_t' if fam == 'dstring' else CT.get(t, f'char[{sz}]'), flags=h(d['type_flags']), size=sz, offs=h(d['offs']) if d['offs'] != 0xFFFFFFFF else None)
            if a in L[:1] and a != roots[ks[0]]: row['unreachable'] = True
            if i == 0 and up and up != roots.get(M.base.get(ks[0])): row['links_to'] = '{0.key}:{1:#x}'.format(*e.where(up))
            if len(ks) > 1: row['also'] = [rid(x) for x in ks[1:]]
            for n in ('max_table_size', 'offs_flags', 'offs_table_size'):
                if d[n] != 0xFFFFFFFF: row[n] = h(d[n]) if n != 'max_table_size' else d[n]
            if d['type_flags'] & 2: row['ctype'] += ' *' if row['offs'] else ''
            if row['offs'] and not d['type_flags'] & 2:
                p = member(cv, eng, d['offs'], sz) if eng and d['offs'] < cv[eng]['size'] else None
                if p: row['member'] = p; row['member_src'] = 'codeview'
                elif d['offs'] < cv.get(eng, {}).get('size', 0): row['member'] = None
            str_ = fam in ('string', 'dstring')
            if d['orig']:
                om, o = e.where(d['orig']); row['orig_addr'] = f'{om.key}:{o:#x}'; row['orig'] = e.cstr(d['orig']) if str_ else value(bytes(e.uc.mem_read(d['orig'], max(4, sz))), t, sz)
            if d['extra']:
                xm, x = e.where(d['extra']); row['extra_addr'] = f'{xm.key}:{x:#x}'; p = d['extra']
                if t == 15:
                    row['enum'] = []
                    while e.r32(p): row['enum'].append([e.cstr(e.r32(p)), s32(e.r32(p + 4))]); p += 8
                elif t != 23: row['extra'] = e.cstr(p)
            ev = [n for n in exp[a] if n.startswith('?evd_')]
            if ev: row['evd'] = ev[0]
            if m is M.m:
                b = e.base[m.key]; j = init.get(a - b) or init.get(a - b + 0x30)
                if j: row['init'] = [j[0], h(j[1])]
            odd = {n: exp[d[n]][0].split('@')[0][1:] if exp[d[n]] else h(d[n]) for n in CB if t and not any(re.match(r'\?me_(gen|int|%s)_' % fam, x) for x in exp[d[n]])}
            if odd: row['nonstandard_callbacks'] = odd
            out.append(row)
    return out, words


def controls(M, rows, words, cv):
    r = {}; rec, _ = evgen.collect(); bad = same = 0; B = M.e.base['duke_base']; iat = {n: M.e.r32(B + a) for a, (d, n) in M.m.imports.items()}
    for b, d in rec.items():
        w = words.get(('duke_base', b))
        if not w: bad += 1; continue
        ok = all((iat[v[1]] == x if v[0] == 'imp' else True) if isinstance(v, tuple) else v == x for v, x in zip(d['w'], w)); same += ok; bad += not ok
    r['evgen_records_equal'] = same; r['evgen_records_differ_or_missing'] = bad; r['records_only_here'] = sum(k[0] == 'duke_base' and k[1] not in rec for k in words)
    by = collections.defaultdict(list); [by[x['owner']].append(x) for x in rows]; r['constructed_member_equals_orig'] = {}; lst = []
    for sh in (0, 8, -8, 4, -4):
        c = collections.Counter()
        for q in M.classes:
            for x in (by.get(rid(q['chain'][-1]), []) if q['chain'] else []):
                if 'orig' not in x or not x['offs'] or int(x['flags'], 16) & 2 or x['accessor'] == 'dstring': continue
                o = int(x['offs'], 16) + sh; b = q['mem'][o:o + max(4, x['size'])].ljust(max(4, x['size']), b'\xCD'); t = ET.index(x['et'][3:]); got = value(b, t, x['size']); z = not x['orig'] or x['orig'] in ([0.0], [0.0] * 3, [0.0] * 4)
                c['nonzero' if not z else 'zero'] += 1; c[('nonzero' if not z else 'zero') + '_equal'] += got == x['orig']
                if not sh and got != x['orig']: lst.append([q['name'], x['name'], x['offs'], x['orig'], got if not isinstance(got, str) else got[:8]])
        r['constructed_member_equals_orig'][f'offset{sh:+d}'] = dict(c)
    r['differ_list'] = lst
    # virtual slot names against the CodeView declarations
    sl = {}
    for k in M.vt:
        n = M.exp_owner.get(k, ('',))[0]
        if n in cv and n in ('entity_base_t', 'entity_t', 'object_e', 'light_e', 'vprocess_t', 'hw_device_t', 'r_device_t', 'dlguard_proc_t', 'pin_t'):
            c = collections.Counter()
            for i, want in cv[n]['slots'].items():
                if want[0] == '~': continue
                got = M.slotname.get((M.intro(k, i), i)); c['equal' if got and got[0] == want else 'none' if not got else f'WRONG {i} {got[0]} != {want}'] += 1
            sl[n] = dict(c)
    r['slot_names_vs_codeview'] = sl
    # hidden-name control: slot names proven by duke_base import thunks predict the exported names of p3shared overrides
    P = mod('p3shared'); c = collections.Counter(); wr = []
    for k in M.vt:
        if k[0] != 'p3shared' or k not in M.exp_owner: continue
        for i in range(M.vt[k]['n']):
            t, _, sn, inh = M.slotinfo(k, i); ex = exports_at(P).get(t, []); q = (M.intro(k, i), i)
            if inh or q[0] == k or q not in M.imp or not ex or i == 2: continue
            n = f'?{sn[0]}@{M.exp_owner[k][0]}{sn[1]}'; c['confirmed' if n in ex else 'refuted'] += 1; n in ex or wr.append((n, ex[:2]))
    r['hidden_override_names'] = dict(c); r['hidden_refuted'] = wr[:8]
    return r


def shapes(M):
    m = M.m; c = collections.defaultdict(list)
    for i, (f, w, calls, er) in enumerate(M.init):
        t = f; b = m.read(f, 5); s = []
        if b[:1] == b'\xe9': t = f + 5 + struct.unpack_from('<i', b, 1)[0]
        for ad, sz, mn, op in cs.disasm_lite(m.read(t, 1500), t):
            for q in m.relocs_in(ad, ad + sz):
                v = m.u32(q) - m.base; n = m.imports.get(v); op = op.replace(hex(v + m.base), ('imp:' + n[1].split('@')[0].lstrip('?')) if n else m.section_of(v) or '?')
            s.append(f'{mn} {op}')
            if mn in ('ret', 'jmp'): break
        k = ' ; '.join(re.sub(r'\b(0x[0-9a-f]+|\d+)\b', '#', x) for x in s); ev = [a for a, n, v in w if n == 4]
        kind = 'evalue' if 'imp:me_' in k else 'call+atexit' if len(re.findall('call', k)) > 1 or (calls and calls[0][0] in ('_onexit', '__dllonexit')) else 'call' if 'call' in k else 'thunk/jmp' if k.endswith('jmp #') else 'stores'
        c[(kind, k)].append((i, f, t, s))
    return c


if __name__ == '__main__':
    M = Model('duke_base')
    if 'shapes' in sys.argv:
        S = shapes(M); kinds = collections.Counter()
        for (k, t), v in S.items(): kinds[k] += len(v)
        print(kinds, 'distinct shapes', len(S))
        for (kd, k), v in sorted(S.items(), key=lambda x: -len(x[1]))[:40]: print(len(v), kd, [hex(x[2]) for x in v[:3]], len(v[0][3]), k[:330])
        sys.exit()
    cv = codeview(); rows, words = collect(M, cv); ctl = controls(M, rows, words, cv)
    nm = [(r['evd'].split('@')[0][5:], r['name']) for r in rows if 'evd' in r]; inside = [r for r in rows if 'member' in r]
    s = dict(properties=len(rows), by_module=dict(collections.Counter(r['addr'].split(':')[0] for r in rows)), classes_with_own_list=len({r['owner'] for r in rows}), distinct_names=len({r['name'] for r in rows}),
             types=dict(collections.Counter(r['et'] for r in rows).most_common()), enum_tables=len({r['extra_addr'] for r in rows if 'enum' in r}), enum_labels=sum(len(r['enum']) for r in {r['extra_addr']: r for r in rows if 'enum' in r}.values()),
             dynamic_arrays=sum(int(r['flags'], 16) & 2 > 0 for r in rows), duke_member_offsets=len({(r['owner'], r['offs']) for r in rows if r['offs'] and r['addr'].startswith('duke') and 'member' not in r}),
             offsets_in_engine_classes=len(inside), with_codeview_member=sum(bool(r['member']) for r in inside), exported_evd=len(nm), evd_name_equals_property=sum(a == b for a, b in nm), evd_differs=[x for x in nm if x[0] != x[1]],
             controls={k: v for k, v in ctl.items() if k != 'differ_list'})
    if BUILD == 'gog': dump(ROOT / 'db/evalues.json', rows, tool='tools/evalues.py', duke_base_sha256=M.m.sha256, summary=s)
    print(json.dumps(s, indent=1)); print('constructed member differs from orig:', len(ctl['differ_list'])); [print(' ', x) for x in ctl['differ_list'][:60]]
