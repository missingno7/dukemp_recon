"""Everything needed to write the C++ of a function, and nothing else: typed disassembly plus the declarations it touches.

  python -I tools/brief.py MODULE RVA [RVA...] [-o]      one brief per function, declarations of all of them once at the end. -o: keep offsets next to member names
  python -I tools/brief.py --type CLASS [FROM-TO] [-m MODULE]    members (offset, type, name), inherited ones included; default module duke_base
  python -I tools/brief.py --slots CLASS [N|N-N] [-m MODULE]         virtual methods by slot
  python -I tools/brief.py --check [N] [SEED] [-v]       self check on N random accepted functions: named members against the accepted source text, size, time

Notation: `[esi.a.b]` member of the object esi points to, `arr[i]` index not resolved to a register, `a|b` union, `+n` offset inside a member, `b[ w[ q[` access of 1, 2, 8 bytes
(nothing: 4). `L1c` = local at (esp on entry - 0x1c), `a1` = first stack argument, `=T` type of a register or local from here on. Jump labels are RVAs. `&x` = address of x, or its slot in
the import table. `~` = from callers only (may be a derived class). `SLOT n` = virtual method our headers do not declare.
`fj< x` = fnstsw/test/jcc: jump if st(0) < operand of the compare before it (NaN not shown).
Types: the headers are compiled with the pinned compiler and -Z7, the CodeView records are read by tools/codeview.py (nothing is parsed from C++ text; `bool` is compiled as `signed
char`, because CodeView does not tell it from unsigned char). They are as good as our headers: a name here is NOT evidence that the original had that type.
Data flow: registers, stack slots, merges of branches. An offset without a proven type stays a number. Types of globals and callees: decorated names, else the header's declaration.
Cache: build/brief/ (key: contents of all headers involved)."""
import bisect, functools, hashlib, json, os, pickle, re, struct, sys, time
from collections import Counter, defaultdict
from math import gcd
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, demangle, match, odis
from odis import MD
from pelib import FIRST_PARTY, ROOT, mod
VERSION = '1'
INC = [ROOT / 'src', ROOT / 'src/include']
MAIN = Path(json.loads((ROOT / '.lane').read_text())['main']) if (ROOT / '.lane').exists() else ROOT


# ---- types: ('p', name) ('*', target, '*' or '&') ('[', element, count) ('c', class) ('e', enum) ('k', const type) ('b', type, position, length) ('f', convention, result, args, class, const)
PSIZE = {'void': 0, 'char': 1, 'signed char': 1, 'unsigned char': 1, 'bool': 1, 'short': 2, 'unsigned short': 2, 'wchar_t': 2, '__int64': 8, 'unsigned __int64': 8, 'double': 8, 'long double': 8}
VOID = ('p', 'void')


def bare(t):
    while t and t[0] == 'k': t = t[1]
    return t


def decl(t, n=''):
    k = t[0]; sp = ' ' + n if n and n[0] != '[' else n
    if k == 'p' or k in 'ce': return t[1] + sp
    if k == 'k': return decl(('*', t[1][1], t[1][2] + 'const '), n).rstrip() if t[1][0] == '*' else 'const ' + decl(t[1], n)
    if k == '*':
        x = bare(t[1]); q = (x[4] + '::' if x[0] == 'f' and x[4] else '') + t[2] + n; return decl(t[1], f'({q})' if x[0] in 'f[' else q)
    if k == '[': return decl(t[1], f'{n}[{t[2]}]')
    if k == 'b': return decl(t[1], n) + f':{t[3]}'
    if k == 'f': return (decl(t[2], '') + (' ' if decl(t[2])[-1] not in '*&' else '') if t[2] else '') + ('__stdcall ' if t[1] == '__stdcall' else '') + n + '(' + ', '.join(decl(x) for x in t[3]) + ')' + (' const' if t[5] else '')
    return '?'


def undec(t):
    """type of tools/demangle.py -> ours"""
    k = t[0]
    if k == 'prim': return ('p', t[1])
    if k == 'named': return ('e' if t[1][0] == 'W' else 'c', t[2])
    if k == 'cv': return ('k', undec(t[2])) if 'const' in t[1] else undec(t[2])
    if k in ('ptr', 'ref'): r = ('*', undec(t[1]), '*&'[k == 'ref']); return ('k', r) if 'const' in t[2] else r
    if k == 'arr':
        r = undec(t[2])
        for n in reversed(t[1]): r = ('[', r, n)
        return r
    return ('f', t[1], undec(t[2]) if t[2] else None, tuple(undec(x) for x in t[3] if x != ('prim', 'void')), t[5], 'const' in t[4])


@functools.lru_cache(None)
def sig(n):
    """decorated name -> (kind, class, base name, type, special)"""
    try: d = demangle.parse(n)
    except Exception: return None
    if d['kind'] == 'data': return 'data', '::'.join(d['scope']), d['base'], undec(d['type']), None
    if d['kind'] == 'function': return 'static' if d['static'] or not d['scope'] else 'method', '::'.join(d['scope']), d['base'], undec(d['type']), d.get('special')


class Types:
    """Classes, enums and C names of one translation unit."""
    def __init__(s, obj):
        import codeview as V
        cv = object.__new__(V.CodeView); cv.leafs, cv.fields, cv.syms, cv.secva = Counter(), Counter(), Counter(), []; T = cv.types = {}; s.cls, s.enum, s.glob = {}, {}, {}
        for x in obj.sections:
            if x.name == '.debug$T':
                if x.data[:4] != b'\2\0\0\0': raise SystemExit('unexpected .debug$T version')
                p = 4; i = 0x1000
                while p + 4 <= len(x.data): n = struct.unpack_from('<H', x.data, p)[0]; T[i] = cv.leaf(V.Cur(x.data, p + 2, p + 2 + n)); i += 1; p += 2 + n
        AGG = ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION'); name = lambda i: T[i]['name'] + (f'#{i:x}' if T[i]['name'].endswith('__unnamed') else ''); memo = {}
        def ty(i):
            if i not in memo: memo[i] = ty_(i)
            return memo[i]
        def ty_(i):
            if i < 0x1000:
                n = {0x10: 'bool'}.get(i & 255) or V.PRIM.get(i & 255, '?'); return ('*', ('p', n), '*') if i >> 8 & 7 else ('p', n)
            t = T[i]; k = t['k']
            if k == 'LF_MODIFIER': return ('k', ty(t['t'])) if t['attr'] & 1 else ty(t['t'])
            if k == 'LF_POINTER': r = ('*', ty(t['t']), '*&'[t['mode'] == 1]); return ('k', r) if t['attr'] >> 10 & 1 and t['mode'] != 1 else r
            if k == 'LF_ARRAY': e = ty(t['t']); z = size(t['t']); return ('[', e, t['size'] // z if z else 0)
            if k in AGG: return ('c', name(i))
            if k == 'LF_ENUM': return ('e', name(i))
            if k == 'LF_BITFIELD': return ('b', ty(t['t']), t['pos'], t['len'])
            if k in ('LF_PROCEDURE', 'LF_MFUNCTION'):
                con = False
                if k == 'LF_MFUNCTION' and t['this'] >= 0x1000: u = T[T[t['this']]['t']] if T[t['this']]['t'] >= 0x1000 else {}; con = u.get('k') == 'LF_MODIFIER' and bool(u['attr'] & 1)
                return ('f', V.CALL.get(t['call'], ''), ty(t['ret']), tuple(('p', '...') if x == 0 else ty(x) for x in T[t['args']]['a']), name(t['cls']) if k == 'LF_MFUNCTION' else None, con)
            return ('p', '?')
        full = {T[i]['name']: i for i in T if T[i]['k'] in AGG and not T[i]['prop'] & 0x80}
        def size(i):
            if i < 0x1000: return 4 if i >> 8 & 7 else V.PSIZE[i & 255]
            t = T[i]; k = t['k']
            if k in AGG: return T[full.get(t['name'], i)]['size']
            return t['size'] if 'size' in t else 4 if k in ('LF_POINTER', 'LF_ENUM') else size(t['t']) if 't' in t else 0
        def fields(f):
            for r in T[f]['m'] if f else ():
                if r['k'] == 'LF_INDEX': yield from fields(r['t'])
                else: yield r
        for i, t in T.items():
            if t['k'] == 'LF_ENUM' and t['f']: s.enum[name(i)] = {r['v']: r['name'] for r in reversed(list(fields(t['f']))) if r['k'] == 'LF_ENUMERATE'}
            if t['k'] not in AGG or t['prop'] & 0x80: continue
            c = dict(kind=t['k'][3:].lower().replace('structure', 'struct'), size=t['size'], bases=[], m=[], st={}, meth=[], n=len(T[t['vshape']]['d']) if t.get('vshape') else 0); s.cls[name(i)] = c
            for r in fields(t['f']):
                k = r['k']
                if k == 'LF_BCLASS': c['bases'].append((r['off'], T[r['t']]['name']))
                elif k == 'LF_MEMBER': c['m'].append((r['off'], r['name'], ty(r['t'])))
                elif k == 'LF_STMEMBER': c['st'][r['name']] = ty(r['t'])
                elif k == 'LF_ONEMETHOD': c['meth'].append((r['name'], ty(r['t']), r['attr'] >> 2 & 7, r['voff']))
                elif k == 'LF_METHOD': c['meth'] += [(r['name'], ty(x), a >> 2 & 7, v) for a, x, v in T[r['ml']]['m']]
        for x in obj.sections:                                   # probe functions (see umbrella) and the data defined here
            if x.name != '.debug$S': continue
            p = 4
            while p + 4 <= len(x.data):
                n, k = struct.unpack_from('<HH', x.data, p); q = p + 4
                if k in (0x100a, 0x100b):                        # S_LPROC32, S_GPROC32
                    t = struct.unpack_from('<I', x.data, q + 24)[0]; a = ty(t) if t >= 0x1000 else None
                    if a and a[0] == 'f' and len(a[3]) == 2 and isinstance(z := bare(a[3][0])[1] if a[3][0][0] in 'ck' else '', str) and (z := re.fullmatch(r'probe_n<(\d+)>', z)): s.glob[int(z[1])] = a[3][1][1]
                    elif a and a[0] == 'f' and (z := x.data[q + 36:q + 36 + x.data[q + 35]].decode('latin1')) and re.fullmatch(r'\w+', z): s.glob['_' + z] = a
                elif k in (0x1007, 0x1008):                      # S_LDATA32, S_GDATA32
                    t = struct.unpack_from('<I', x.data, q)[0]; l = x.data[q + 10]; s.glob.setdefault('_' + x.data[q + 11:q + 11 + l].decode('latin1'), ty(t))
                p += 2 + n


TEXT = {}
def text(p):
    if p not in TEXT:
        try: TEXT[p] = p.read_text(encoding='latin1')
        except OSError: TEXT[p] = None
    return TEXT[p]


def save(f, x):
    """another process may read the file at the same time"""
    f.parent.mkdir(parents=True, exist_ok=True); t = f.with_name(f'{f.name}.{os.getpid()}'); t.write_bytes(pickle.dumps(x))
    try: t.replace(f)
    except OSError: t.unlink(missing_ok=True)


def closure(files):
    """All project files the given ones include (text search: too many files are harmless)."""
    seen = {}; todo = list(files)
    while todo:
        p = todo.pop()
        if p in seen or text(p) is None: continue
        seen[p] = text(p)
        for h in re.findall(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', seen[p], re.M):
            for d in (p.parent, *INC):
                if text(q := (d / h)) is not None: todo.append(q); break
    return seen


def units(key): return [u for p in sorted((ROOT / 'config').glob('units*.json')) for u in json.loads(p.read_text())['units'] if u['module'] == key and u['src'].endswith('.cpp')]


def cached(tag, src, files, names, flags):
    """Types of a source text; compiled when any file changed. names: C names whose declared type is asked for."""
    fs = closure(files); h = hashlib.sha1(repr((VERSION, src, flags, names, sorted((str(p.relative_to(ROOT)), t) for p, t in fs.items() if p.is_relative_to(ROOT)))).encode()).hexdigest()[:16]
    d = ROOT / 'build/brief'; f = d / f'{tag}_{h}.pkl'
    for p in (f, MAIN / 'build/brief' / f.name):
        if p.exists(): return pickle.loads(p.read_bytes())
    from coff import Obj
    lines = src.split('\n'); note = []; words = set(re.findall(r'\w+', ' '.join(fs.values()))); ask = [n for n in names if n in words]
    hf = d / f'hint_{tag}.pkl'                                       # what did not compile last time (saves rounds after a header change); forgotten after some hours or when the list of headers changes
    try: hint = pickle.loads(hf.read_bytes()) if time.time() - hf.stat().st_mtime < 14400 else {}
    except (OSError, EOFError, pickle.UnpicklingError): hint = {}
    if hint.get('src') == src: ask = [n if n not in hint['drop'] else None for n in ask]; note = list(hint['note']); lines = ['' if l in note else l for l in lines]
    else: hint = {}
    asked = [n for n in names if n in words]; rounds = 0
    pre = 'template<int N> struct probe_n {}; template<class I, class T> void probe_f(I, T *) {}\n'
    for _ in range(40):
        probe = [f'void probe_{i}() {{ probe_f(probe_n<{i}>(), &{n}); }}' for i, n in enumerate(ask) if n]
        body = '\n'.join(lines) + '\n' + pre + '\n'.join(probe); first = len(lines) + 2
        try: o = cc.build(body + '\n', ['-Od', '-MD', '-GX', '-Z7', '-W0', '-Dbool=signed char', *flags], name=f'{tag}.cpp'); break
        except cc.CompileError as e:
            rounds += 1; bad = {(m[1].replace('\\', '/').split('/')[-1], int(m[2])) for m in re.finditer(r'^(.+?)\((\d+)\) : (?:fatal )?error', str(e), re.M)}; own = {l for f_, l in bad if f_ == f'{tag}.cpp'.lower() or f_ == f'{tag}.cpp'}
            if not bad: raise SystemExit(str(e)[-600:])
            hit = [l for l in own if l >= first]
            if hit and len(own) == len(bad):
                live = [i for i, n in enumerate(ask) if n]
                for l in hit:
                    if l - first < len(live): ask[live[l - first]] = None
                continue
            nm = next(iter(sorted(f_ for f_, l in bad if f_ != f'{tag}.cpp')), None)              # a header that does not compile here: leave out the first include that brings it in
            k = next((i for i, x in enumerate(lines) if '#include "' in x and (nm is None or nm in {p.name.lower() for p in closure([INC[1] / x.split('"')[1]])})), None) if nm else next((l - 1 for l in sorted(own) if l <= len(lines)), None)
            if k is None: raise SystemExit(str(e)[-600:])
            note.append(lines[k]); lines[k] = ''
    else: raise SystemExit(f'{tag}: headers do not compile: {note}')
    t = Types(Obj(o)); g = {('_' + ask[k] if isinstance(k, int) else k): v for k, v in t.glob.items()}; r = dict(cls=t.cls, enum=t.enum, glob=g, note=note)
    for old in d.glob(f'{tag}_*.pkl'): time.time() - old.stat().st_mtime > 3600 and old.unlink(missing_ok=True)
    if rounds: save(hf, dict(src=src, note=note, drop={n for n, k in zip(asked, ask) if k is None}))
    save(f, r); return r


def harvest(key, U, acc, m):
    """rva -> (symbol, source file): data symbols at which accepted functions prove an address (the relocations of the matching object). Recomputed only for changed source files."""
    f = ROOT / f'build/brief/data_{key}.pkl'; old = {}
    for p in (MAIN / f'build/brief/data_{key}.pkl', f):
        try: old.update(pickle.loads(p.read_bytes()))
        except (OSError, EOFError, pickle.UnpicklingError): pass
    by = defaultdict(dict)
    for r, v in acc.items(): by[v['unit']][v['name']] = r
    hh = {u['src']: hashlib.sha1(((text(ROOT / u['src']) or '') + repr(sorted(by[u['src']].items()))).encode()).hexdigest() for u in U}; todo = [u for u in U if (old.get(u['src']) or [0])[0] != hh[u['src']] and by[u['src']]]
    if todo:
        import lane
        try: objs = lane.cached_build(todo)
        except (SystemExit, OSError):
            objs = []
            for u in todo:
                try: objs += lane.cached_build([u])
                except (SystemExit, OSError): objs.append(None)
        for u, o in zip(todo, objs):
            d = {}
            for g in match.functions(o, key, u['src']) if o else ():
                r = by[u['src']].get(g.name)
                for off, y, k in g.relocs if r is not None else ():
                    if k != match.DIR32 or match.PRIVATE.match(y.name) or y.name.startswith('__imp_') or y.name[:1] == '.' or y.type == 0x20: continue
                    a = m.u32(r + off) - m.base - struct.unpack_from('<I', g.data, off)[0]
                    if 0x1000 <= a < m.size and not m.in_text(a): d[a] = y.name
            old[u['src']] = (hh[u['src']], d)
        save(f, old)
    return {a: (n, src) for src, (_, d) in old.items() for a, n in d.items()}


class World:
    """Types and names of one module."""
    def __init__(s, key):
        s.key, s.m, s.names = key, mod(key), odis.names(key); s.crt = {n.lstrip('_') for l, n in s.m.imports.values() if l.startswith('msvcrt') and n[0] != '?'}; s.homes = set(); s.unit = {}; U = units(key); hs = Counter()
        for u in U:
            for h in re.findall(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', text(ROOT / u['src']) or '', re.M): hs[h] += (INC[1] / h).exists()
        if key == 'duke_base': hs.update({p.relative_to(INC[1]).as_posix(): 1 for p in (INC[1] / 'game').rglob('*.h')})
        hs = sorted((h for h in hs if hs[h]), key=lambda h: (h != 'prism3d/prism3d.h', h.startswith('p3/if_'), -hs[h], h))        # most used first: of two headers that exclude each other the rarer one goes to a second unit
        s.flags = sorted({f for u in U for f in u.get('flags', []) if f[:2] in ('-I', '-D')})
        cn = sorted({n.removeprefix('__imp_').lstrip('_') for n in s.names.values() if n[0] != '?' and not n.startswith('__imp_?')} - {''})
        pre = '#include <windows.h>\n#undef RGB\n#include <stddef.h>\n' * (key in ('prism3d', 'input', 'ds8', 'dx8', 'gl')); s.db = []; n = 0
        while hs and n < 4:
            d = cached(f'{key}{n or ""}', pre + '\n'.join(f'#include "{h}"' for h in hs), [INC[1] / h for h in hs], cn, s.flags); s.db.append(d); n += 1
            if len(d['note']) >= len(hs): break
            hs = [x.split('"')[1] for x in d['note'] if '"' in x]
        s.note = s.db[-1]['note']
        s.acc = {int(k.split(':')[1], 16): v for k, v in json.loads((ROOT / 'config/accepted.json').read_text()).items() if k.split(':')[0] == key}
        s.own = defaultdict(list); s.vt = {}; s.table = {}; own = {key: {r: n[4:-5] for r, n in s.names.items() if n.startswith('??_7') and n.endswith('@@6B@')}}
        for row in json.loads((ROOT / 'db/vtables.json').read_text())['rows']:
            if not row['cls']: continue
            k, v = row['vtable'].split(':'); c = own[k].get(int(v, 16)) if k in own else None; row['cls'] = c or next((x for x in (row['cls'], row['cls'] + '_e', row['cls'] + '_t') if s.cls(x)), row['cls']); s.table.setdefault(row['cls'], {}).update({x[0]: (k, int(x[1], 16)) for x in row['slots'] if len(x) > 1 and isinstance(x[1], str) and x[1].startswith('0x')})
            if k == key:
                s.vt[int(v, 16)] = row['cls']
                for x in row['slots']:
                    if len(x) > 1 and isinstance(x[1], str) and x[1].startswith('0x'): s.own[int(x[1], 16)].append((row['cls'], x[0]))
        s.data = harvest(key, U, s.acc, s.m); s.names = {r: n.split('|')[-1] for r, n in s.names.items()}
        for r, (n, u) in s.data.items(): s.names.setdefault(r, n)
        for r, n in s.names.items():
            if n.startswith('??_7') and n.endswith('@@6B@'): s.vt.setdefault(r, n[4:-5])

        s.sorted = sorted(r for r in s.names if s.m.section_of(r) in ('.data', '.rdata'))

    def home(s, src):
        """types private to one source file"""
        if not src or src in s.homes: return False
        s.homes.add(src); p = ROOT / src
        if not p.exists() or p.suffix != '.cpp': return False
        try: d = cached('unit_' + p.stem, f'#include "{src.removeprefix("src/")}"', [p], [], s.flags); s.db.append(d); s.unit[src] = d['glob']; s.cls.cache_clear(); s.slots.cache_clear(); return True
        except (SystemExit, cc.CompileError): return False

    @functools.lru_cache(None)
    def cls(s, n):
        for d in s.db:
            if n in d['cls']: return d['cls'][n]
    def enum(s, n): return next((d['enum'][n] for d in s.db if n in d['enum']), {})
    def size(s, t):
        t = bare(t); k = t[0]
        if k == 'p': return PSIZE.get(t[1], 4)
        if k == '[': return s.size(t[1]) * t[2]
        if k == 'c': c = s.cls(t[1]); return c['size'] if c else 0
        return s.size(t[1]) if k == 'b' else 0 if k == 'f' else 4
    def bases(s, n):
        out = []; c = s.cls(n)
        while c and c['bases']: n = c['bases'][0][1]; out.append(n); c = s.cls(n)
        return out
    def derived(s, a, b): return b in s.bases(a)
    def poly(s, n): c = s.cls(n); return bool(c and c['n'])

    @functools.lru_cache(None)
    def slots(s, n, off=0):
        """{slot: (class that declares it last, name, type)} of the virtual table at offset off"""
        c = s.cls(n)
        if not c: return {}
        b = next(((o, x) for o, x in c['bases'] if s.cls(x) and o <= off < o + max(s.cls(x)['size'], 1) and (o or off or s.poly(x))), None); t = dict(s.slots(b[1], off - b[0])) if b else {}
        plain = lambda f: (tuple(str(x).replace('unsigned char', 'bool') for x in f[3]), f[5]) if f[0] == 'f' else None
        for name, f, prop, voff in c['meth']:
            if prop == 2 or f[0] != 'f': continue
            if voff is not None and prop in (4, 6):
                if off == 0: t[voff // 4] = (n, name, f)
                continue
            d = name[0] == '~'
            for i, (c0, n0, f0) in list(t.items()):
                if d and n0 == '__vecDelDtor' or n0 == name and plain(f0) == plain(f): t[i] = (n, name, f)
        if off == 0:                                             # the compiler writes an introducing virtual of an overload list without its slot: take the name from the original table
            for i in range(c['n']):
                if i not in t and (e := s.table.get(n, {}).get(i)) and (g := sig(odis.names(e[0]).get(e[1], ''))) and any(x[0] == g[2] for x in c['meth']): t[i] = (n, g[2], g[3])
        return t

    def at(s, t, off, stride=0, size=4, fp=None, mask=None, lea=False):
        """Path of offset off in a type: (text, declaring class, member name, member offset, member type, rest) or None. stride: off is only known up to multiples of it."""
        t = bare(t); path = ''; own = None
        z = s.size(t)
        if t[0] != '[' and z and (off >= z or off < 0 or stride):  # pointer into an array of t
            if stride and stride % z == 0: path = '[i]' ; off %= z; stride = 0
            elif t[0] != 'c' and off % z == 0 and not stride: path = f'[{off // z}]'; off = 0
            elif stride and t[0] != 'c': return None
            elif off >= z or off < 0: return None
        while True:
            t = bare(t)
            if t[0] == 'c':
                c = s.cls(t[1]); n = t[1]
                if not c: return None
                if off == 0 and not stride and size == 4 and s.poly(n) and not (c['bases'] and any(o == 0 and s.poly(b) for o, b in c['bases'])): return path + '.vt', n, 'vt', 0, ('v', n), 0
                b = next((x for x in c['bases'] if s.cls(x[1]) and x[0] <= off < x[0] + s.cls(x[1])['size'] and not (s.cls(x[1])['size'] == 1 and not s.cls(x[1])['m'])), None)
                m = [x for x in c['m'] if x[0] <= off < x[0] + s.size(x[2])]
                if b and not m: t = ('c', b[1]); off -= b[0]; continue
                if not m: return None
                if len(m) > 1:                                   # union or bit fields: what fits the access best
                    w = lambda x: (s.size(x[2]) == size and x[0] == off, fp is not None and (bare(x[2]) == ('p', 'float')) == fp, -x[0]); k = max(map(w, m)); m = [x for x in m if w(x) == k]
                if mask is not None and size == 1 and all(bare(x[2])[0] == 'b' for x in m): m = [x for x in m if mask << 8 * (off - x[0]) >> bare(x[2])[2] & (1 << bare(x[2])[3]) - 1] or m
                o, mn, mt = m[0]; mn = '|'.join(x[1] for x in m); off -= o; path += '.' + mn
                if lea and not off and not stride: return path, n, mn, o, mt, 0
                own = (n, mn, o, mt if len(m) == 1 else ('b', bare(mt)[1], 0, 8) if bare(mt)[0] == 'b' else mt); t = mt
                if len(m) > 1: return path, *own, off
            elif t[0] == '[':
                z = s.size(t[1])
                if not z: return None
                if stride and stride % z: return None
                path += '[i]' if stride else f'[{off // z}]'; off %= z; stride = 0; t = t[1]
            else:
                if stride: return None
                return path or ('' if off else '*'), *(own or (None, None, 0, t)), off


def show(w, t): return decl(t)


# ---- data flow. Values: ('P', type, offset, stride) pointer; ('V', class, offset) virtual table; ('F', name, type) function; ('S', offset) stack address; ('M', k) multiple of k;
#      ('C', n) constant; ('A', site) fresh memory; ('E', enum). Stack offsets are relative to esp on entry: 0 return address, 4 first argument.
X = MD.reg_name
R32 = {**{x: x for x in ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp', 'esp')}, **{a + b: f'e{a}x' for a in 'abcd' for b in 'lhx'}, 'si': 'esi', 'di': 'edi', 'bp': 'ebp', 'sp': 'esp'}
FP = lambda i: i.mnemonic[0] == 'f'


def join(a, b):
    """a: old value at the merge point"""
    if a == b: return a
    if a is None or b is None: return None
    if b == ('C', 0) and a[0] in 'PA': return a
    if a == ('C', 0) and b[0] in 'PA': return b
    if a[0] == b[0] == 'P' and a[1] == b[1]: g = gcd(gcd(a[3], b[3]), abs(a[2] - b[2])); return ('P', a[1], a[2], g) if g > 3 else None
    k = lambda v: v[1] if v[0] in 'MC' and isinstance(v[1], int) else None
    if a[0] in 'MC' and b[0] in 'MC': g = gcd(k(a), k(b)); return ('M', g) if g > 1 else None
    return None


class Flow:
    def __init__(s, w, rva, this=None, args=None, fn=None, probe=False):
        s.w, s.m, s.rva = w, w.m, rva; s.size = match.extents(w.key).get(rva) or odis.guess_size(w.m, rva); s.fresh, s.loc, s.calls, s.guess = {}, {}, {}, 1; s.escaped = set()
        end = rva + s.size; s.jt = {}; s.ins = []
        for i in MD.disasm(s.m.read(rva, s.size), rva):
            if i.address >= end: break
            s.ins.append(i)
            for o in i.operands:                                 # jump tables behind the code
                if o.type == 3 and rva < (v := (o.mem.disp & 0xffffffff) - s.m.base) < rva + s.size:
                    if v > i.address: end = min(end, v)
                    if i.mnemonic == 'jmp':
                        t = []
                        while v + 4 * len(t) < rva + s.size and rva <= (x := s.m.u32(v + 4 * len(t)) - s.m.base) < rva + s.size: t.append(x)
                        s.jt[i.address] = t
        s.ins = [i for i in s.ins if i.address < end]; s.idx = {i.address: k for k, i in enumerate(s.ins)}; s.fn, s.args0 = fn, args or {}
        s.entry = {'ecx': this} if this else {}
        for s.guess in (1, 2, 0):
            for _ in range(3):
                n = (dict(s.fresh), dict(s.loc)); s.run()
                if n == (s.fresh, s.loc): break
            if s.balanced: break

    def run(s):
        s.balanced = True; st = {'esp': ('S', 0), **s.entry}
        for k, t in s.args0.items(): st[k] = t
        s.before = {s.rva: st}; todo = [s.rva]; n = 0; heads = set()
        while todo and n < 60 * len(s.ins) + 500:
            a = todo.pop(); st = dict(s.before[a])
            while a in s.idx:
                n += 1; i = s.ins[s.idx[a]]; s.before[a] = dict(st) if a not in heads else s.before[a]; s.step(i, st); nx = []
                g = i.mnemonic
                if g[0] == 'j':
                    nx = [i.operands[0].imm] if i.operands[0].type == 2 else s.jt.get(a, [])
                if g not in ('jmp', 'ret'): nx = [*nx, a + i.size]
                if g[0] != 'j' and a + i.size not in heads and (g != 'ret') and a + i.size not in s.targets: a += i.size; continue
                for t in nx:
                    if t not in s.idx: continue
                    old = s.before.get(t) if t in heads else None; heads.add(t)
                    if old is None: s.before[t] = dict(st); todo.append(t)
                    else:
                        new = {k: v for k in old if (v := join(old[k], st.get(k))) is not None}
                        if new != old: s.before[t] = new; todo.append(t)
                break

    @functools.cached_property
    def targets(s): return {i.operands[0].imm for i in s.ins if i.mnemonic[0] == 'j' and i.operands[0].type == 2} | {x for t in s.jt.values() for x in t}

    # -- addresses
    def ea(s, st, o):
        """value of the address of a memory operand"""
        d = o.mem.disp & 0xffffffff; d -= (d >> 31) << 32; b, x = o.mem.base and st.get(X(o.mem.base)), o.mem.index
        if x:
            v = st.get(X(x)); k = o.mem.scale * (v[1] if v and v[0] == 'M' else 1)
            if v and v[0] == 'P' and o.mem.scale == 1 and not (b and b[0] == 'P'): v, b = b, v; k = v[1] if v and v[0] == 'M' else 1; return ('P', b[1], b[2] + d, gcd(b[3], k))
            if not o.mem.base:
                a = (d & 0xffffffff) - s.m.base; t = s.globaltype(a) if 0x1000 <= a < s.m.size else None
                return ('P', t, 0, k) if t else ('M', k) if not d else None
            if v and v[0] == 'C' and b: return s.plus(b, v[1] * o.mem.scale + d)
            if b and b[0] == 'P': return ('P', b[1], b[2] + d, gcd(b[3], k))
            if b and b[0] == 'M' and not d: return ('M', gcd(b[1], k)) if gcd(b[1], k) > 1 else None
            if b is None and X(o.mem.base) == X(x) and not d: return ('M', o.mem.scale + 1)
            if v and v[0] == 'M' and X(o.mem.base) == X(x) and not d: return ('M', v[1] * (o.mem.scale + 1))
            return None
        if not o.mem.base: return ('G', (d & 0xffffffff) - s.m.base) if o.mem.segment == 0 else None
        return s.plus(b, d)
    @staticmethod
    def plus(v, d):
        if not v: return None
        return ('P', v[1], v[2] + d, v[3]) if v[0] == 'P' else ('S', v[1] + d) if v[0] == 'S' else ('A', v[1], d) if v[0] == 'A' and len(v) == 2 and d else v if not d else ('C', v[1] + d) if v[0] == 'C' else None

    def globaltype(s, a):
        n = s.w.names.get(a)
        if not n: return None
        n = n.removeprefix('__imp_'); g = sig(n) if n[0] == '?' else None
        if g: return g[3]
        if a in s.w.data and s.w.data[a][0] == n: s.w.home(u := s.w.data[a][1]); return (s.w.unit.get(u) or {}).get(n)
        for d in s.w.db:
            t = d['glob'].get(n) or d['glob'].get('_' + n)
            if t: return t

    def enclosing(s, a):
        """(address, type) of the named object that contains a"""
        k = s.w.sorted; i = bisect.bisect_right(k, a) - 1
        if i >= 0 and a - k[i] < 0x10000 and (t := s.globaltype(k[i])) and bare(t)[0] in 'c[' and a - k[i] < s.w.size(t): return k[i], t

    def callee(s, a):
        """(name, function type, class if it is a method, special) of the function at a"""
        n = s.w.names.get(a); g = sig(n) if n and n[0] == '?' else None
        if g and g[0] != 'data': return n, g[3], g[1] if g[0] == 'method' else None, g[4]
        t = s.globaltype(a) if n else None
        if n and not t and a in s.w.acc and s.w.home(s.w.acc[a]['unit']): t = s.globaltype(a)
        return n, t if t and t[0] == 'f' else None, None, None

    def value(s, t):
        """value of something of type t just loaded"""
        t = bare(t)
        if t[0] == '*': x = bare(t[1]); return ('F', None, x) if x[0] == 'f' else ('P', x, 0, 0) if x != VOID and x[1] != '?' else None
        return ('E', t[1]) if t[0] == 'e' else None

    def load(s, st, i, o):
        v = s.ea(st, o)
        if v is None: return None
        if v[0] == 'S': return st.get(v[1]) if o.size == 4 else None
        if v[0] == 'G':
            n = s.w.names.get(v[1], '')
            if n.startswith('__imp_'):
                t = s.globaltype(v[1]); g = sig(n[6:]) if n[6] == '?' else None
                if g and g[0] == 'data': t = g[3]
                if t and t[0] != 'f': return ('I', n[6:], bare(t[1])) if t[0] == '*' and bare(t[1])[0] == 'f' else ('P', t, 0, 0)
                return ('F', n[6:], t) if t else ('F', n[6:], None)
            t = s.globaltype(v[1])
            if o.size == 4 and not t and not n and (b := s.enclosing(v[1])): return s.deref(('P', b[1], v[1] - b[0], 0))
            if not t or o.size != 4: return None
            return ('P', bare(t)[1], 0, 0) if bare(t)[0] == '[' and 0 else s.value(t) if bare(t)[0] != 'c' else s.deref(('P', t, 0, 0))
        if v[0] == 'I': return ('F', v[1], v[2])
        return s.deref(v) if v[0] == 'P' and o.size == 4 else None
    def deref(s, v):
        r = s.w.at(v[1], v[2], v[3])
        if not r or r[5]: return None
        if r[4][0] == 'v': return ('V', v[1][1] if bare(v[1])[0] == 'c' and not v[3] and s.vclass(v) else r[1], v[2] if bare(v[1])[0] == 'c' and s.vclass(v) else 0)
        t = s.leaf(r[4], r[0]); return s.value(t) if t else None
    def vclass(s, v): return s.w.slots(v[1][1], v[2])
    @staticmethod
    def leaf(t, path):
        """type reached after the array indices at the end of a path"""
        t = bare(t)
        while t[0] == '[': t = bare(t[1])
        return t

    def pops(s, a, seen=()):
        return pops(s.w.key, a)

    def step(s, i, st):
        g = i.mnemonic; ops = i.operands; E = st.get('esp')
        def put(o, v):
            if o.type == 1:
                r = R32.get(X(o.reg))
                if r: st[r] = v if o.size == 4 else None
                if r and st[r] is None: del st[r]
            elif o.type == 3:
                a = s.ea(st, o)
                if a and a[0] == 'S':
                    if v is None: st.pop(a[1], None)
                    else: st[a[1]] = v
        def get(o):
            if o.type == 2: return ('C', o.imm)
            if o.type == 1: return st.get(X(o.reg))
            return s.load(st, i, o)
        if g == 'push':
            v = get(ops[0])
            if E and E[0] == 'S':
                st['esp'] = ('S', E[1] - 4); st.pop(E[1] - 4, None)
                if v: st[E[1] - 4] = v
        elif g == 'pop':
            v = st.pop(E[1], None) if E and E[0] == 'S' else None
            if E and E[0] == 'S': st['esp'] = ('S', E[1] + 4)
            put(ops[0], v)
        elif g == 'mov':
            v = get(ops[1])
            if ops[1].type == 2 and ops[1].size == 4 and 0x1000 <= (a := (ops[1].imm & 0xffffffff) - s.m.base) < s.m.size and s.m.section_of(a) in ('.rdata', '.data', '.text'):
                if ops[0].type == 3 and a in s.w.vt:
                    b = s.ea(st, ops[0]); c = s.w.vt[a]
                    if b and b[0] == 'A' and (b[1] not in s.fresh or s.w.derived(c, s.fresh[b[1]])): s.fresh[b[1]] = c
                    if b and b[0] == 'A':
                        for k in [k for k in st if st[k] and st[k][0] == 'A' and st[k][1] == b[1]]: st[k] = s.plus(('P', ('c', c), 0, 0), st[k][2] if len(st[k]) > 2 else 0)
                    if b and b[0] == 'S': s.loc.setdefault(b[1], ('c', c))
                t = s.globaltype(a); v = ('G', a) if not t else ('P', bare(t)[1] if bare(t)[0] == '[' else t, 0, 0) if t[0] != 'f' else None
                if v and v[0] == 'G': v = None
            put(ops[0], v)
        elif g == 'lea':
            v = s.ea(st, ops[1])
            if v and v[0] == 'S': s.escaped.add(v[1])
            if v and v[0] == 'G': v = ('P', t, 0, 0) if (t := s.globaltype(v[1])) else None
            put(ops[0], v)
        elif g in ('add', 'sub') and ops[0].type == 1 and ops[0].size == 4:
            r = X(ops[0].reg); a, b = st.get(r), get(ops[1]); v = None
            if b and b[0] == 'C': n = b[1] - (1 << 32 if b[1] >> 31 & 1 and b[1] > 0 else 0); v = s.plus(a, n if g == 'add' else -n) if a and a[0] in 'PSCA' else ('M', gcd(a[1], n)) if a and a[0] == 'M' and gcd(a[1], n) > 1 else None
            elif g == 'add':
                if b and b[0] == 'P' and not (a and a[0] == 'P'): a, b = b, a
                k = b[1] if b and b[0] == 'M' else 1
                if a and a[0] == 'P': v = ('P', a[1], a[2], gcd(a[3], k))
                elif a and a[0] == 'M' and gcd(a[1], k) > 1: v = ('M', gcd(a[1], k))
            put(ops[0], v)
        elif g in ('shl', 'imul') and ops[0].type == 1 and ops[-1].type == 2 and ops[0].size == 4:
            a = get(ops[1]) if len(ops) == 3 else st.get(X(ops[0].reg)); k = ops[-1].imm if g == 'imul' else 1 << (ops[-1].imm & 31); put(ops[0], ('M', abs(k) * (a[1] if a and a[0] == 'M' else 1)) if 1 < abs(k) < 1 << 24 else None)
        elif g in ('xor', 'sub') and ops[0].type == ops[1].type == 1 and ops[0].reg == ops[1].reg: put(ops[0], ('C', 0))
        elif g in ('cmp', 'test', 'nop') or g[0] == 'j': pass
        elif g == 'xchg': a, b = get(ops[0]), get(ops[1]); put(ops[0], b); put(ops[1], a)
        elif g == 'leave':
            b = st.get('ebp'); st['esp'] = s.plus(b, 4) if b else None; st.pop('ebp', None)
        elif g == 'ret':
            if not E or E[1] != 0: s.balanced = False
        elif g == 'call': s.call(i, st)
        else:
            for r in i.regs_access()[1]:
                r = R32.get(X(r))
                if r and r != 'esp': st.pop(r, None)
            if ops and ops[0].type == 3 and g[0] != 'f': put(ops[0], None)
            elif g[:3] in ('fst', 'fis'): put(ops[0], None)
            if g.startswith('rep') or g[:4] in ('movs', 'stos'):
                for r in ('esi', 'edi', 'ecx'): st.pop(r, None)
        if st.get('esp') is None: st.pop('esp', None)

    def target(s, i, st):
        """(name or None, type or None, class or None, special, rva or None, virtual (class, slot) or None)"""
        o = i.operands[0]
        if o.type == 2: a = o.imm & 0xffffffff; return *s.callee(a), a, None
        if o.type == 1: v = st.get(X(o.reg))
        else:
            v = s.ea(st, o)
            if v and v[0] == 'V' : pass
            b = o.mem.base and st.get(X(o.mem.base))
            if b and b[0] == 'V' and not o.mem.index:
                k = o.mem.disp // 4; r = s.w.slots(b[1], b[2]).get(k); return (r[1], r[2], r[0], None, None, (b[1], k)) if r else (None, None, b[1], None, None, (b[1], k))
            v = s.load(st, i, o)
        if v and v[0] == 'F':
            g = sig(v[1]) if v[1] and v[1][0] == '?' else None; n = v[1] or (s.w.names.get(s.ea(st, o)[1]) if o.type == 3 and s.ea(st, o) and s.ea(st, o)[0] == 'G' else None)
            return n, v[2], g[1] if g and g[0] == 'method' else None, g and g[4], None, None
        if o.type == 3 and (v := s.ea(st, o)) and v[0] == 'G': return s.w.names.get(v[1]), None, None, None, None, None
        return None, None, None, None, None, None

    def call(s, i, st):
        n, t, c, sp, a, virt = s.target(i, st); E = st.get('esp'); E = E[1] if E else None; ecx = st.get('ecx'); pop = None
        ptr = E is not None; args = []
        if t and sp not in ('ctor', 'dtor') and t[3] and t[3][-1] == ('p', '...'): pop = 0
        elif t:
            z = sum(max(4, s.w.size(x) + 3 & ~3) for x in onstack(s.w, t)); known = all(s.w.size(x) for x in t[3]); r = bare(t[2]) if t[2] else VOID
            pop = 0 if t[1] == '__cdecl' else z + 4 * (r[0] == 'c' and (c is not None or s.w.size(r) > 8 or not s.w.size(r))) if known else None
        if a is not None and (p := s.pops(a)) is not None: pop = p
        if virt and pop is None and (e := s.w.table.get(virt[0], {}).get(virt[1])) and (p := pops(*e)) is not None: pop = p
        if n and n.lstrip('_') in ('chkstk', 'alloca_probe'):
            v = st.get('eax'); st['esp'] = ('S', E - v[1]) if E is not None and v and v[0] == 'C' else None; return
        if pop is None and n: x = n.removeprefix('__imp_').lstrip('_').split('@')[0]; pop = 0 if x in s.w.crt else syspops().get(x)
        if E is not None and t:
            k = E + 4 * (bool(t[2]) and bare(t[2])[0] == 'c' and (c is not None or s.w.size(t[2]) > 8))
            for x, r in zip(t[3], ('ecx', 'edx')) if t[1] == '__fastcall' else ():
                if (v := st.get(r)) and v[0] == 'S' and x[0] == '*' and bare(x[1])[0] == 'c' and s.w.size(x[1]): s.local(v[1], bare(x[1]))
            for x in onstack(s.w, t):
                v = st.get(k); args.append(v); y = bare(x)
                if v and v[0] == 'S' and y[0] == '*' and bare(y[1])[0] in 'c' and s.w.size(y[1]): s.local(v[1], bare(y[1]))
                k += max(4, s.w.size(x) + 3 & ~3)
        if c and ecx and ecx[0] == 'S' and not virt: s.local(ecx[1], ('c', c))
        if sp == 'ctor' and ecx and ecx[0] == 'A' and len(ecx) == 2: s.fresh[ecx[1]] = c
        s.calls[i.address] = (a, ecx, {k: st.get(E + k * 4) for k in range(8)} if E is not None else {})
        if pop is None and E is not None and s.guess:            # unknown callee: caller cleans up, or everything pushed since the last call goes. Verified at ret.
            k = s.idx[i.address]; nx = [j for j in s.ins[k + 1:k + 6]]; cd = None if s.guess == 2 else next((j for j in nx if j.mnemonic in ('pop', 'call', 'ret') or j.mnemonic == 'add' and j.op_str.startswith('esp,')), None)
            if cd and cd.mnemonic == 'add': pop = 0
            else:
                pop = 0; j = k - 1
                while j >= 0 and s.ins[j].mnemonic not in ('call', 'ret') and s.ins[j].mnemonic[0] != 'j' and not (s.ins[j].mnemonic == 'sub' and s.ins[j].op_str.startswith('esp')):
                    g = s.ins[j]; pop += 4 * (g.mnemonic == 'push' and not (g.op_str in ('ebx', 'esi', 'edi', 'ebp') and j < 12 and all(q.mnemonic in ('push', 'mov', 'sub') for q in s.ins[:j]))); j -= 1
        for r in ('eax', 'ecx', 'edx'): st.pop(r, None)
        st['esp'] = ('S', E + pop) if E is not None and pop is not None else None
        if st['esp'] is None: del st['esp']
        for k in [k for k in st if isinstance(k, int) and (E is not None and k < E + (pop or 0) or any(e <= k < e + 0x40 for e in s.escaped) and k < 0)]: del st[k]
        if sp == 'ctor' and ecx: st['eax'] = ecx
        elif n and n.startswith(('??2@', '__imp_??2@')) or n and n.lstrip('_') in ('mem_sys_alloc', 'imp__mem_sys_alloc'): c = s.fresh.get(i.address); st['eax'] = ('P', ('c', c), 0, 0) if c else ('A', i.address)
        elif t and t[2] and (v := s.value(t[2])): st['eax'] = v

    def local(s, off, t):
        old = s.loc.get(off)
        if old is None: s.loc[off] = t
        elif old != t and old != 'x' and not (t[0] == 'c' and old[0] == 'c' and s.w.derived(old[1], t[1])): s.loc[off] = t if old[0] == t[0] == 'c' and s.w.derived(t[1], old[1]) else 'x'


def onstack(w, t):
    """argument types that are passed on the stack"""
    if t[1] != '__fastcall': return t[3]
    n = 0; out = []
    for x in t[3]:
        if n < 2 and w.size(x) <= 4 and bare(x) != ('p', 'float') and bare(x)[0] != 'c': n += 1
        else: out.append(x)
    return tuple(out)


@functools.lru_cache(None)
def syspops():
    """name -> bytes of arguments, from the @n names of the import libraries"""
    f = ROOT / 'build/brief/syspops.pkl'
    if f.exists(): return pickle.loads(f.read_bytes())
    d = {}
    for l in ('KERNEL32', 'USER32', 'GDI32', 'ADVAPI32', 'WINMM', 'WSOCK32', 'SHELL32', 'OLE32', 'OPENGL32', 'DSOUND', 'DINPUT', 'COMCTL32', 'IMAGEHLP', 'VERSION'):
        p = cc.TREE / f'VC98/LIB/{l}.LIB'
        if p.exists(): d.update({n.decode(): int(k) for n, k in re.findall(rb'__imp__(\w+)@(\d+)\0', p.read_bytes())})
    save(f, d); return d


@functools.lru_cache(None)
def pops(key, a, depth=0):
    """bytes the function at a removes from the stack"""
    m = mod(key); n = match.extents(key).get(a)
    if not m.in_text(a): return None
    for i in MD.disasm(m.read(a, n or 0x400), a):
        if i.mnemonic == 'ret': return i.operands[0].imm if i.operands else 0
        if i.mnemonic == 'jmp' and i.operands[0].type == 2 and n and not a <= i.operands[0].imm < a + n: return pops(key, i.operands[0].imm, depth + 1) if depth < 4 else None
        if i.mnemonic == 'jmp' and i.operands[0].type == 3 and i.address == a:
            x = m.imports.get((i.operands[0].mem.disp & 0xffffffff) - m.base); k = x and x[0].removesuffix('.dll').removesuffix('.exe')
            if k in FIRST_PARTY: r = next((r for _, r, q in mod(k).exports if q == x[1]), None); return pops(k, r, depth + 1) if r and depth < 4 else None
            return 0 if x and x[0].startswith('msvcrt') and x[1][0] != '?' else syspops().get(x[1]) if x else None
    return None


# ---- output
def hx(n): return str(n) if -10 < n < 10 else hex(n)
def fl(x): r = f'{x:.7g}'; return r + ('' if set(r) & set('.en') else '.0') + 'f'


FCMP = {(1, 'jne'): '<', (1, 'je'): '>=', (0x40, 'jne'): '==', (0x40, 'je'): '!=', (0x41, 'jne'): '<=', (0x41, 'je'): '>', (0x41, 'jp'): '>', (0x41, 'jnp'): '<=', (0x44, 'jp'): '!=', (0x44, 'jnp'): '==', (5, 'jp'): '>=', (5, 'jnp'): '<'}


class Brief:
    def __init__(s, w, offsets=False):
        s.w, s.offs = w, offsets; s.used = defaultdict(dict); s.protos = {}; s.enums = {}; s.miss = defaultdict(dict); s.named = {}; s.globals = {}; s.chains = set(); s.mask = None; s.narrow = False

    # -- which class, which signature
    def owner(s, r):
        """(class, slot) from the original virtual tables: the class that introduces this body"""
        o = s.w.own.get(r, []); c = [x for x in o if all(x[0] == y[0] or s.w.derived(y[0], x[0]) for y in o)]
        return c[0] if c else None
    def identity(s, r):
        """(decorated name, class of `this`, function type, slot row)"""
        n = s.w.names.get(r); g = sig(n) if n and n[0] == '?' else None; o = s.owner(r); c = t = None
        if g and g[0] != 'data': t = g[3]; c = g[1] if g[0] == 'method' else None
        elif n: t = (s.w.unit.get(s.source(r)[0]) or {}).get(n if n[0] == '_' else '_' + n) or next((x for d in s.w.db if (x := d['glob'].get(n) or d['glob'].get('_' + n)) and x[0] == 'f'), None)
        t = t if t and t[0] == 'f' else None
        if o and not g: c = o[0]; v = s.w.slots(o[0]).get(o[1]); t = v[2] if v else None
        return n, c, t, o
    @functools.lru_cache(None)
    def callers(s, r):
        """what the callers pass: (this, {argument word: value}) where all of them agree"""
        T, A, n = None, {}, 0
        for q in sorted(match.callers(s.w.key).get(r, ()))[:5]:
            _, c, t, _ = s.identity(q); f = Flow(s.w, q, ('P', ('c', c), 0, 0) if c else None, s.params(t, c))
            for a, ecx, st in f.calls.values():
                if a != r: continue
                p = lambda v: v if v and v[0] == 'P' and bare(v[1])[0] == 'c' and not v[2] and not v[3] else None
                x, y = p(ecx), {k: p(v) for k, v in st.items() if p(v)}
                T, A = (x, y) if not n else (T if T == x else None, {k: v for k, v in A.items() if y.get(k) == v}); n += 1
        return T, A
    def hidden(s, t, c): return bool(t and t[2] and bare(t[2])[0] == 'c' and (c or s.w.size(t[2]) > 8))
    def params(s, t, c):
        d = {}; k = 4 + 4 * s.hidden(t, c)
        for x in t[3] if t else ():
            v = Flow.value(None, x)
            if v: d[k] = v
            k += max(4, s.w.size(x) + 3 & ~3)
        return d

    # -- operands
    def use(s, r):
        path, c, n, off, t, rest = r
        if c and n != 'vt':
            s.used[c][off, n] = t; s.named[c, n] = 1
            b = bare(t)
            while b[0] in '[*': b = bare(b[1])
            if b[0] == 'e' or b[0] == 'b' and bare(b[1])[0] == 'e': s.enums.setdefault((bare(b[1]) if b[0] == 'b' else b)[1], set())
        elif c: s.named[c, 'vt'] = 1
    def names_on(s, t, off, stride, size, fp, lea=False):
        """record every class on the way down, so that the nested types are declared too"""
        r = s.w.at(t, off, stride, size, fp, s.mask, lea)
        if not r: return None
        s.use(r); return r
    def outer(s, t, off, stride):
        """members passed on the way to a nested one"""
        t = bare(t)
        if t[0] == 'c':
            z = s.w.size(t)
            if z and stride and stride % z == 0 or z and not 0 <= off < z: off %= z; stride = 0
        while True:
            t = bare(t)
            if t[0] == '[':
                z = s.w.size(t[1])
                if not z or stride and stride % z: return
                off %= z; stride = 0; t = t[1]; continue
            if t[0] != 'c' or not (c := s.w.cls(t[1])): return
            m = [x for x in c['m'] if x[0] <= off < x[0] + s.w.size(x[2])]
            if len(m) == 1:
                if bare(s.leaf(m[0][2]))[0] == 'c': s.use(('', t[1], m[0][1], m[0][0], m[0][2], 0))
                off -= m[0][0]; t = m[0][2]; continue
            b = next((x for x in c['bases'] if s.w.cls(x[1]) and x[0] <= off < x[0] + s.w.cls(x[1])['size']), None)
            if m or not b: return
            t = ('c', b[1]); off -= b[0]
    def leaf(s, t): return Flow.leaf(t, '')
    def stack(s, off, f, size=4, fp=None, lea=False):
        if off == 0: return 'retaddr'
        if off > 0:
            t = f.type; k = 4
            if s.hidden(t, f.cls):
                if off == 4: return 'aret'
                k = 8
            for n, x in enumerate(t[3] if t else (), 1):
                z = max(4, s.w.size(x) + 3 & ~3)
                if k <= off < k + z: r = s.names_on(x, off - k, 0, size, fp) if bare(x)[0] == 'c' else None; return f'a{n}' + (r[0] if r else f'+{off - k}' if off > k else '')
                k += z
            return f'a{off // 4}' + (f'+{off % 4}' if off % 4 else '')
        for b, t in f.loc.items():
            if t != 'x' and b <= off < b + s.w.size(t):
                r = None if lea and off == b else s.names_on(t, off - b, 0, size, fp, lea)
                if lea and off == b: s.typed.setdefault(f'L{-b:x}', t); return f'L{-b:x}'
                if r: s.typed.setdefault(f'L{-b:x}', t); return f'L{-b:x}{r[0]}' if r[0] != '.vt' else f'L{-b:x}.vt'
        return f'L{-off:x}'
    def glob(s, a, i, o):
        w = s.w; n = w.names.get(a); sec = w.m.section_of(a); fp = FP(i)
        if n and not re.match(r'\?\?_C@|__real@', n):
            t = f'{odis.short(n)}' if n[0] != '?' and not n.startswith('__imp_?') else (sig(n.removeprefix('__imp_')) or [0, '', odis.short(n)]); 
            if isinstance(t, (tuple, list)): t = (t[1] + '::' if t[1] else '') + t[2]
            t = ('&' if n.startswith('__imp_') else '') + t.removeprefix('imp ').removeprefix('_' if n[0] == '_' else '\0'); return t, n
        if sec == '.rdata' and o is not None:
            if fp and i.mnemonic[1] != 'i': return (fl(struct.unpack_from('<f', w.m.img, a)[0]) if o.size == 4 else repr(struct.unpack_from('<d', w.m.img, a)[0])), None
        if (b := s.flow.enclosing(a)) and (r := s.names_on(b[1], a - b[0], 0, o.size if o else 0, fp, o is None)): return s.glob(b[0], i, o)[0] + r[0] + (f'+{r[5]}' if r[5] else ''), None
        return f'{(sec or "?").lstrip(".")}_{a:x}', None
    def imm(s, i, v):
        w = s.w; a = (v & 0xffffffff) - w.m.base
        if w.m.base + 0x1000 <= (v & 0xffffffff) < w.m.base + w.m.size and (not w.m.relocs or any(1 for _ in w.m.relocs_in(i.address, i.address + i.size))):
            if a in w.vt and a not in w.names: return f'{w.vt[a]}::vftable'
            n = w.names.get(a)
            if not n or n.startswith('??_C@'):
                z = w.m.img[a:a + 400].split(b'\0')[0]
                if w.m.section_of(a) in ('.rdata', '.data') and z and all(9 <= c < 127 for c in z): return json.dumps(z.decode())
                if w.m.section_of(a) == '.rdata' and w.m.img[a] == 0 and not n: return '""'
            if n and n.startswith('??_7'): return f'{n[4:].split("@")[0]}::vftable'
            return '&' * (w.m.section_of(a) != '.text' and w.m.in_text(a) is False) + s.glob(a, i, None)[0]
        e = v >> 23 & 0xff
        if i.mnemonic in ('mov', 'push') and v & 0xffffffff > 0xfffff and 0x68 <= e <= 0x96 and i.operands[-1].size == 4 and len(z := fl(struct.unpack('<f', struct.pack('<I', v & 0xffffffff))[0])) < 9: return z if v & 0xffffff else f'{v & 0xffffffff:#x}({z})'
        return hx(v)
    def mem(s, i, o, st, f):
        w = s.w; v = f.ea(st, o); fp = FP(i) or None; pre = {1: 'b', 2: 'w', 8: 'q', 10: 't'}.get(o.size, '')
        if i.mnemonic == 'lea' or s.narrow: pre = ''
        raw = lambda: pre + '[' + ('fs:' if o.mem.segment else '') + '+'.join(x for x in (X(o.mem.base) if o.mem.base else '', (X(o.mem.index) + (f'*{o.mem.scale}' if o.mem.scale > 1 else '')) if o.mem.index else '') if x) + ('' if not o.mem.disp and (o.mem.base or o.mem.index) else (f'{"-" if o.mem.disp < 0 else "+"}{hx(abs(o.mem.disp))}' if o.mem.base or o.mem.index else hx(o.mem.disp))) + ']'
        if v and v[0] == 'S': return pre + f'[{s.stack(v[1], f, o.size, fp, i.mnemonic == "lea")}]', None
        if v and v[0] == 'G' and 0x1000 <= v[1] < w.m.size:
            t, n = s.glob(v[1], i, o); ty = f.globaltype(v[1]) if n else None
            if ty and not n.startswith('__imp_') and bare(ty)[0] == 'c': r = s.names_on(ty, 0, 0, o.size, fp); return pre + f'[{t}{r[0] if r else ""}]', r and r[4]
            if ty: s.globals.setdefault(t, ty)
            return (t if t[-1] == 'f' and t[0] in '-0123456789' or not n and re.match(r'-?[\d.]', t) else pre + f'[{t}]'), ty
        if o.mem.disp and not o.mem.base and o.mem.index and 0x1000 <= (a := (o.mem.disp & 0xffffffff) - w.m.base) < w.m.size: return pre + f'[{s.glob(a, i, o)[0]}+{X(o.mem.index)}*{o.mem.scale}]', None
        if v and v[0] == 'P' and bare(v[1])[0] == 'c':
            c = bare(v[1]); reg = X(o.mem.base) if o.mem.base else X(o.mem.index); other = o.mem.index and o.mem.base
            r = w.at(v[1], v[2], v[3], o.size if i.mnemonic != 'lea' else 0, fp, s.mask & 255 << 0 if s.mask is not None and o.size == 1 else None, i.mnemonic == 'lea')
            b = st.get(reg); idx = X(o.mem.index) if other else ''
            if b and b[0] == 'P' and b[2] and not b[3] and c[0] == 'c' and not other and (q := w.at(b[1], b[2], lea=True)) and q[1] and q[2] != 'vt' and not q[5] and bare(q[4])[0] == 'c' and 0 <= v[2] - b[2] < w.size(q[4]) and (i.mnemonic != 'lea' or o.mem.disp):
                r = w.at(q[4], v[2] - b[2], 0, o.size, fp, None, i.mnemonic == 'lea'); v = ('P', q[4], v[2] - b[2], 0); b = None
            if other and not (b and b[0] == 'P' and b[1] == v[1]): idx, reg = reg, X(o.mem.index); b = st.get(reg)
            if r:
                p = r[0]; s.use(r); s.outer(v[1], v[2], v[3])
                if r[5]: p += f'+{hx(r[5])}'
                if i.mnemonic == 'lea' and r[5] == 0 and not v[3] and c[0] == 'c' and not v[2]: return raw(), None
                if o.mem.disp < 0 and v[3] and p.count('[i]') == 1: p = p.replace('[i]', f'[i{o.mem.disp // v[3]}]')     # an element in front of the index
                if idx and '[i]' in p and p.count('[i]') == 1 and not b[3] and not (st.get(idx) or 'x')[0] == 'M': p = p.replace('[i]', f'[{idx}]')
                if b and b[0] == 'P' and (b[2] or b[3]) and c[0] == 'c' and not s.offs: reg = f'{reg}{{{hx(b[2])}}}' if b[2] and not b[3] else reg
                sz = w.size(s.leaf(r[4])) if r[4][0] != 'v' else 4
                if (n := r[2]) and n.startswith(('unk_', 'pad_')): s.missing(c, v[2] - 0, o, i, fp, n)
                return ('' if sz == o.size and not r[5] else pre) + '[' + reg + (hx(o.mem.disp).join('+ ') if s.offs and o.mem.disp else '') + p + ']', s.leaf(r[4]) if r[4][0] != 'v' and not r[5] else None
            if c[0] == 'c' and i.mnemonic != 'lea': s.missing(c, v[2], o, i, fp, '')
        return raw(), None
    def missing(s, c, off, o, i, fp, n):
        w = s.w; z = w.size(c); k = {1: 'byte', 2: 'word', 8: 'double' if fp else 'qword'}.get(o.size, 'float' if fp and i.mnemonic[1] != 'i' else 'dword')
        e = s.miss[c[1]].setdefault(off, [set(), n if n else ('class not declared' if not w.cls(c[1]) else f'beyond its size {z:#x}: derived class?' if off >= z or off < 0 else 'no member')]); e[0].add(k)

    def callname(s, f, i, st):
        n, t, c, sp, a, virt = f.target(i, st)
        if virt:
            if not n: return f'{virt[0]} SLOT {virt[1]}' + (f' (table: {odis.short(odis.names(e[0]).get(e[1], hex(e[1])))})' if (e := s.w.table.get(virt[0], {}).get(virt[1])) else '')
            s.protos[f'{c} slot {virt[1]}: {decl(t, n)}'] = 1; return f'{c}::{n}'
        if not n: return None if a is None else f'{a:#x}' + (f' ({pops(s.w.key, a) // 4} args)' if pops(s.w.key, a) else '')
        n = n.removeprefix('__imp_'); g = sig(n) if n[0] == '?' else None
        if g:
            q = (g[1] + '::' if g[1] else '') + g[2]
            if g[2][0] == '`' : return q
            if g[0] == 'data': t and s.protos.setdefault(decl(('*', t, '*'), q)); return q
            if g[1] or not n.startswith(('??2@', '??3@')): s.protos[('static ' if g[1] and g[0] == 'static' else '') + decl(g[3], q)] = 1
            return q
        q = n.removeprefix('_')
        if t: s.protos[decl(t, q)] = 1
        return q

    def body(s, f):
        out = []; w = s.w; s.typed = {}; s.flow = f; T = f.targets; prev = {}; run = []; eh = False; raws = 0
        def flush():
            if run: out.append(' ' + run[0][0] + ' ' + ', '.join(x[1] for x in run)); run.clear()
        skip = set(); h = f.ins[:10]
        if (k := next((k for k, i in enumerate(h) if i.mnemonic == 'mov' and i.op_str == 'dword ptr fs:[0], esp'), None)) is not None:
            z = [i for i in h[:k + 1] if i.mnemonic == 'push' and (i.op_str in ('-1', '0xffffffff') or i.operands[0].type == 2 and w.m.in_text((i.operands[0].imm & 0xffffffff) - w.m.base) or i.op_str == 'eax') or 'fs:[0]' in i.op_str]
            if len(z) == 5: skip = {i.address for i in z}; out.append(' EH frame, L4 = state')
        for i in f.ins:
            if i.address in skip: continue
            st = f.before.get(i.address); g = i.mnemonic; line = ''
            if i.address in T: flush(); out.append(f'{i.address:x}:')
            if st is None: st = {}; line = '  ; not reached'
            if g in ('push', 'pop'):
                if run and run[0][0] != g: flush()
                s.mask = None; s.narrow = False; o = i.operands[0]; run.append((g, i.op_str if o.type == 1 else s.mem(i, o, st, f)[0] if o.type == 3 else s.imm(i, o.imm))); continue
            flush()
            if g in ('nop', 'int3') or re.fullmatch(r'lea (\w+), (?:dword ptr )?\[\1\]|mov (\w+), \2', f'{g} {i.op_str}'): continue
            if g[0] == 'j' and i.operands[0].type == 2:
                a = i.operands[0].imm; out.append(f' {g} {a:x}' if a in f.idx else f' {g} {s.callname(f, i, st) or hex(a)}'); continue
            if g == 'jmp' and i.address in f.jt: out.append(f' jmp switch[{i.op_str.split("[")[1].split("*")[0]}] ' + ' '.join(f'{k}:{x:x}' for k, x in enumerate(f.jt[i.address]))); continue
            if g == 'call' or g == 'jmp':
                n = s.callname(f, i, st); o = i.operands[0]; t = s.mem(i, o, st, f)[0] if o.type == 3 else i.op_str
                v = o.type == 3 and f.ea(st, o); out.append(f' {g} {n}' if n and (o.type != 3 or v and v[0] == 'G') else f' {g} {X(o.mem.base)}->{n}' if n and o.type == 3 and o.mem.base and (st.get(X(o.mem.base)) or 'x')[0] == 'V' else f' {g} {t}' + (f' ; {n}' if n else '')); continue
            j = f.idx[i.address]; nx = f.ins[j:j + 3]
            if g == 'fnstsw' and len(nx) == 3 and nx[1].mnemonic == 'test' and nx[1].op_str.startswith('ah, ') and (z := FCMP.get((nx[1].operands[1].imm, nx[2].mnemonic))) and not {q.address for q in nx[1:]} & T:
                skip.update(q.address for q in nx[1:]); out.append(f' fj{z} {nx[2].operands[0].imm:x}'); continue
            tx = []; ty = None; s.mask = next((o.imm for o in i.operands if o.type == 2), None) if g in ('test', 'and', 'or') else None
            s.narrow = any(o.type == 1 for o in i.operands) and not g.startswith(('movsx', 'movzx', 'f'))
            for k, o in enumerate(i.operands):
                if o.type == 3: x, t = s.mem(i, o, st, f); ty = ty or t; tx.append(x)
                elif o.type == 2: tx.append(None)
                else:
                    r = X(o.reg); tx.append(r); v = st.get(r)
                    if v and v[0] == 'E' and g == 'cmp': ty = ty or ('e', v[1])
            for k, o in enumerate(i.operands):
                if o.type == 2:
                    b = bare(ty) if ty else None; v = o.imm
                    if b and b[0] == 'b': b = bare(b[1])
                    if b and b[0] == 'e' and g in ('mov', 'cmp') and v in (e := w.enum(b[1])): s.enums.setdefault(b[1], set()).add(v); tx[k] = e[v]
                    elif b == ('p', 'float') and g == 'mov' and v: tx[k] = fl(struct.unpack('<f', struct.pack('<I', v & 0xffffffff))[0])
                    else: tx[k] = s.imm(i, v)
            if i.mnemonic.startswith('rep') or g[:4] in ('movs', 'stos', 'scas', 'cmps'): tx = []
            note = ''
            if g == 'add' and i.operands[0].type == 1 and i.operands[1].type == 2 and (v := st.get(X(i.operands[0].reg))) and v[0] == 'P' and not v[3] and bare(v[1])[0] == 'c' and (r := w.at(v[1], v[2] + i.operands[1].imm, lea=True)) and r[1] and not r[5]: s.use(r); note = f' ;={r[0]}'
            if g == 'mov' and i.operands[0].type == 1 and i.operands[1].type == 1 and i.op_str.endswith('ecx') and st.get('ecx') == f.entry.get('ecx') is not None: note = ' ;=this'
            out.append((f' {g} ' + ', '.join(tx)).rstrip() + note + line)
        flush(); return out

    def brief(s, r):
        w = s.w; key = w.key; f0 = match.census()[key].get(r) or {}; src, near = s.source(r); w.home(src); n, c, t, o = s.identity(r)
        this = ('P', ('c', c), 0, 0) if c else None; args = s.params(t, c); tilde = ''
        if not n or not t:
            T, A = s.callers(r)
            import todo
            if not this and T and todo.form(w.m, r, match.extents(key).get(r, 16)).startswith('this'): this = T; tilde = f'this ~{T[1][1]}*'
            if not t and A: args = {4 + 4 * k: v for k, v in A.items()}; tilde += ''.join(f' a{k + 1} ~{v[1][1]}*' for k, v in A.items() if k < (pops(key, r) or 0) // 4 or not pops(key, r) and k < 2)
        f = Flow(w, r, this, args); f.type, f.cls = t, c; b = s.body(f); g = sig(n) if n and n[0] == '?' else None
        nm = ('static ' if g[0] == 'static' and g[1] else '') + decl(g[3], (g[1] + '::' if g[1] else '') + g[2]) if g else decl(t, n.removeprefix('_')) if n and t else n or ('unnamed ' + (f'{pops(key, r) // 4} stack args' if pops(key, r) else 'no stack args or cdecl') if not t else decl(t, (o[0] + '::' if o else '') + w.slots(o[0])[o[1]][1]))
        C = sorted(match.callers(key).get(r, ())); fmt = lambda q: (x[0] + '::' if False else '') + (self_.split('(')[0] if (self_ := s.brieflabel(q)) else '')
        h = f'## {key}:{r:#x} {match.extents(key).get(r, f.size)} bytes  {nm}' + (f'  {tilde.strip()}' if tilde else '')
        l = []
        if o: l.append((f'slot {o[1]} of {o[0]}' + (f' (+{len(w.own[r]) - 1} tables)' if len(w.own[r]) > 1 else '')))
        if (c or o) and (k := c or o[0]) not in s.chains: s.chains.add(k); l.append('chain ' + ' : '.join([k, *w.bases(k)]))
        if C: l.append('from ' + ', '.join(f'{q:#x} {fmt(q)}'.strip() for q in C[:3]) + (f' +{len(C) - 3}' if len(C) > 3 else ''))
        l.append(f'{"in" if r in w.acc else "near"} {src}' if src else 'no source file near')
        tw = s.twin(r, f0)
        if tw: l.append('same code: ' + tw)
        if not f.balanced: l.append('stack depth not proven: esp operands may be raw or wrong')
        return [h, ' | '.join(l)] + ([' '.join(f'{k}={decl(v)}' for k, v in s.typed.items())] if s.typed else []) + b
    def brieflabel(s, r):
        n = s.w.names.get(r); g = sig(n) if n and n[0] == '?' else None; return ((g[1] + '::' if g[1] else '') + g[2]) if g else (n or '').removeprefix('_') or (f'{o[0]}[{o[1]}]' if (o := s.owner(r)) else '')
    def source(s, r):
        a = s.w.acc
        if r in a: return a[r]['unit'], r
        k = done(s.w.key); i = bisect.bisect_left(k, r); o = s.owner(r); p = f'src/duke_base/classes/{o[0]}.cpp' if o else ''
        if p and (ROOT / p).exists(): return p, r
        return (a[k[i - 1]]['unit'], k[i - 1]) if i else (None, None)
    def twin(s, r, f0):
        if match.extents(s.w.key).get(r, 0) < 24: return ''
        for k, q in twins().get(f0.get('nh'), []):
            if (k, q) != (s.w.key, r): v = accepted()[f'{k}:{q:#x}']; l = locate(ROOT / v['unit'], v['name']); return f'{k}:{q:#x} {plainname(v["name"])} {v["unit"]}' + (f':{l[0]}-{l[1]}' if l else '')
        return ''

    def decls(s):
        w = s.w; out = []
        for c, d in s.used.items():
            if c in ('vec2_t', 'vec3_t', 'vec4_t', 'quat_t', 'matrix_t'): continue
            q = w.cls(c); out.append(f'{q["kind"]} {c}' + (f' : {", ".join(b for _, b in q["bases"])}' if q['bases'] else '') + f' ({q["size"]:#x}) ' + '; '.join(f'{o:#x} {decl(t, n)}' for (o, n), t in sorted(d.items(), key=lambda x: x[0])))
        for e, v in s.enums.items():
            a = w.enum(e); k = sorted(a) if len(a) <= 24 else sorted(v)
            if a: out.append(f'enum {e} {{ ' + ', '.join(f'{a[x]}={x}' for x in k) + (' ...' if len(k) < len(a) else '') + ' }')
        for n, t in s.globals.items():
            if bare(t)[0] != 'f' and not (bare(t)[0] == '*' and bare(bare(t)[1])[0] == 'f'): out.append(f'extern {decl(t, n)}')
        out += list(s.protos)
        for c, d in s.miss.items():
            by = defaultdict(list)
            for o, (k, why) in sorted(d.items()): by[why].append(f'{hx(o)} {"/".join(sorted(k))}')
            out += [f'UNDECLARED {c}: ' + ', '.join(v) + f'  ({k})' for k, v in by.items()]
        return out


@functools.lru_cache(None)
def accepted(): return json.loads((ROOT / 'config/accepted.json').read_text())
@functools.lru_cache(None)
def done(key): return sorted(int(k.split(':')[1], 16) for k in accepted() if k.split(':')[0] == key)
@functools.lru_cache(None)
def twins():
    d = defaultdict(list)
    for k in accepted():
        m, q = k.split(':'); q = int(q, 16); f = match.census().get(m, {}).get(q)
        if f and f['kind'] == 'function' and f.get('nh'): d[f['nh']].append((m, q))
    return d


def plainname(n): g = sig(n) if n[0] == '?' else None; return ((g[1] + '::' if g[1] else '') + g[2]) if g else n


@functools.lru_cache(None)
def locate(p, name):
    """(first line, last line, text) of a function definition, found by its qualified name (location only)"""
    g = sig(name) if name[0] == '?' else None; q = (g[1] + '::' if g and g[1] else '') + (g[2] if g else name.lstrip('_').split('@')[0]); L = (text(p) or '').split('\n')
    for i, l in enumerate(L):
        if q in l and l[:1] not in ' \t/#' and re.search(r'(?<![\w:])' + re.escape(q) + r'\s*\(', l) and not l.rstrip().endswith(';'):
            j = i
            while j < len(L) and not L[j].startswith('}') and not (j == i and l.rstrip().endswith('}')): j += 1
            return i + 1, j + 1, '\n'.join(L[i:j + 1])


def run(key, rvas, offsets=False):
    w = World(key); b = Brief(w, offsets); out = [x for r in rvas for x in b.brief(r)]; d = b.decls()
    return out + (['## declarations', *d] if d else []) + [f'note: not compiled into the types: {n}' for n in w.note], b


def main(a):
    if '--check' in a: return check([x for x in a if x != '--check'])
    key = a.pop(a.index('-m') + 1) if '-m' in a else 'duke_base'; a = [x for x in a if x != '-m']
    if len(a) > 2 and a[1] in ('--type', '--slots'): key = a.pop(0)                 # MODULE --slots CLASS works as well
    if a[0] in ('--type', '--slots'):
        w = World(key); n = a[1]
        if not w.cls(n):
            for p in [u['src'] for u in units(key) if re.search(rf'\b(class|struct)\s+{re.escape(n)}\b', text(ROOT / u['src']) or '')][:2]: w.home(p)
        c = w.cls(n)
        if not c: print(f'{n}: ' + (f'enum {w.enum(n)}' if w.enum(n) else f'no such type in the headers of {key}')); return 1
        if a[0] == '--slots':
            t = w.slots(n); print('\n'.join(f'{i} {t[i][0]}: {decl(t[i][2], t[i][1])}' if i in t else f'{i} ?' for i in (range(int(a[2].split('-')[0], 0), int(a[2].split('-')[-1], 0) + 1) if len(a) > 2 else range(max([c['n'], *(k + 1 for k in t)]))))); return 0
        lo, hi = (int(x, 16) for x in a[2].split('-')) if len(a) > 2 else (0, 1 << 30); print(f'{c["kind"]} {n} ({c["size"]:#x})' + ''.join(f' : {b}' for b in w.bases(n)))
        def rec(n, base):
            q = w.cls(n)
            for o, b in q['bases']: w.cls(b) and rec(b, base + o)
            m = [f'{base + o:#x} {decl(t, x)}' for o, x, t in q['m'] if lo <= base + o < hi or base + o < lo < base + o + w.size(t)]
            if m: print(f'{n}: ' + '; '.join(m))
        rec(n, 0); return 0
    print('\n'.join(run(a[0], [int(x, 16) for x in a[1:] if x[0] != '-'], '-o' in a)[0])); return 0


# ---- self check
def inlines(key):
    """name -> words of the bodies of functions defined in headers and units (rough text search, for --check only)"""
    d = defaultdict(set)
    for p in {p for u in units(key) for p in closure([ROOT / u['src']])} | (set((INC[1] / 'game').rglob('*.h')) if key == 'duke_base' else set()):
        t = re.sub(r'//[^\n]*|/\*.*?\*/', '', text(p) or '', flags=re.S)
        for z in re.finditer(r'(~?\w+|operator\W+)\s*\([^(){};]*(?:\([^()]*\)[^(){};]*)*\)\s*(?:const\s*)?(:[^{};]*)?\{', t):
            j = z.end(); n = 1
            while j < len(t) and n: n += (t[j] == '{') - (t[j] == '}'); j += 1
            if j - z.start() < 3000: d[z[1].strip()] |= set(re.findall(r'~?\w+', z.group(0) + t[z.end():j]))
        for z in re.finditer(r'#define (\w+)((?:[^\\\n]|\\.|\\\n)*)', t): d[z[1]] |= set(re.findall(r'\w+', z[2]))
    return d


def check(a):
    """Precision: every member the brief names must be a word of the accepted source of that function, or of an inline function reachable from it. Recall: member words after `.` or `->`."""
    import random
    verbose = '-v' in a; a = [int(x) for x in a if x[0] != '-']; N, seed = (a + [60, 1])[:2] if len(a) > 1 else ((a or [60])[0], 1); rnd = random.Random(seed); pool = defaultdict(list)
    for k, v in accepted().items():
        m, r = k.split(':')
        if '|' not in v['name'] and m in FIRST_PARTY and v['size'] >= 48 and v['unit'].endswith('.cpp'): pool[m].append((int(r, 16), v))
    want = [(m, *x) for m, n in (('duke_base', N * 5 // 10), ('prism3d', N * 2 // 10), ('p3shared', N * 2 // 10)) for x in rnd.sample(pool[m], n)]
    rest = [(m, *x) for m in pool if m not in ('duke_base', 'prism3d', 'p3shared') for x in pool[m]]; want += rnd.sample(rest, N - len(want))
    W = {}; I = {}; tot = Counter(); bad = []; lost = Counter(); t1 = time.time()
    for m, r, v in want:
        w = W.setdefault(m, None) or World(m); W[m] = w; src = locate(ROOT / v['unit'], v['name'])
        if m not in I: I[m] = inlines(m)
        if not src: tot['no source text'] += 1; continue
        b = Brief(w); out = '\n'.join(b.brief(r)); dec = '\n'.join(b.decls()); plain = '\n'.join(odis.dis(w.m, r, match.extents(m)[r], False)); tot['n'] += 1; tot['brief'] += len(out); tot['decls'] += len(dec); tot['odis'] += len(plain); tot['unbalanced'] += 'stack depth' in out
        body = re.sub(r'//[^\n]*|"[^"\n]*"', '', src[2]); words = set(re.findall(r'~?\w+', body)); reach = set(words); g = sig(v['name']) if v['name'][0] == '?' else None
        if g and g[1]: reach |= {g[1]}
        for _ in range(4):
            more = set().union(*(I[m][x] for x in list(reach) if x in I[m]), *(I[m][x] for x in I[m] if x.startswith('operator')))
            if g and g[4] in ('ctor', 'dtor') or 1:          # objects constructed or destroyed implicitly
                more |= {x for c in reach if w.cls(c) for x in (c, '~' + c)}
            if more <= reach: break
            reach |= more
        for c, n in b.named:
            if n == 'vt': continue
            p = set(n.split('|')); k = 'direct' if p & words else 'inline' if p & reach or g and g[4] in ('ctor', 'dtor') and any(x[1] in p and Flow.leaf(x[2], '')[0] == 'c' for x in w.cls(c)['m']) else 'wrong'; tot[k] += 1
            if k == 'wrong': bad.append(f'{m}:{r:#x} {c}.{n}')
        members = {n for c in {c for c, _ in b.named} | ({g[1], *w.bases(g[1])} if g and g[1] else set()) if w.cls(c) for _, n, _ in w.cls(c)['m']}
        used = {x for x in re.findall(r'(?:\.|->)(\w+)\b(?!\s*\()', body)} | (words & members if g and g[0] == 'method' else set()); got = {x for _, n in b.named for x in n.split('|')}
        used = {x for x in used if any(x == n for d in w.db for c in d['cls'].values() for _, n, _ in c['m'])}
        for x in used: tot['member words'] += 1; tot['found'] += x in got; x in got or lost.update([f'{m}:{r:#x} {x}'])
        if any(k.startswith('UNDECLARED') for k in dec.split('\n')): tot['with undeclared'] += 1
    named = tot['direct'] + tot['inline'] + tot['wrong']
    print(f"{tot['n']} functions ({tot['no source text']} without located source): {named} members named, in the source {tot['direct']}, through an inline function or implicit constructor {tot['inline']}, NOT FOUND {tot['wrong']} ({100 * tot['wrong'] / max(named, 1):.1f} %)")
    print(f"members of the source shown by the brief: {tot['found']}/{tot['member words']}; stack depth not proven: {tot['unbalanced']}; characters: briefs {tot['brief']} + declarations {tot['decls']}, plain odis {tot['odis']} ({100 * tot['brief'] / max(tot['odis'], 1):.0f} + {100 * tot['decls'] / max(tot['odis'], 1):.0f} %); {time.time() - t1:.1f} s")
    print('\n'.join(bad)); verbose and print('missing:', ', '.join(lost)); return 1 if tot['wrong'] > named * .05 else 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
