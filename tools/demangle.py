"""Structured demangler for the Visual C++ 5/6 name grammar.  parse(name) -> dict; undname(d) -> dbghelp-style text; decl(type, name) -> C++.

  python -I tools/demangle.py NAME...     structured parse
  python -I tools/demangle.py --check     cross-check every decorated name of the 17 modules + pmd COFF against dbghelp and llvm-undname

Types are tuples: ('prim', s) ('named', key, qualified) ('ptr'|'ref', target, cv_of_pointer) ('func', cc, ret, params, this_cv, cls) ('arr', dims, elem)
('cv', cv, type).  key is the class-key letter of the mangling: V class, U struct, T union, W4 enum (W = enum, digit = underlying type)."""
import ctypes, json, re, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
KEY = {'V': 'class', 'U': 'struct', 'T': 'union', 'W4': 'enum'}
PRIM = dict(C='signed char', D='char', E='unsigned char', F='short', G='unsigned short', H='int', I='unsigned int', J='long', K='unsigned long',
            M='float', N='double', O='long double', X='void')
PRIM2 = dict(N='bool', J='__int64', K='unsigned __int64', W='wchar_t')
CV = dict(A='', B='const', C='volatile', D='const volatile')
CC = dict(A='__cdecl', B='__cdecl', C='__pascal', D='__pascal', E='__thiscall', G='__stdcall', I='__fastcall', J='__fastcall')
OPS = {**{k: 'operator' + v for k, v in {'2': ' new', '3': ' delete', '4': '=', '5': '>>', '6': '<<', '7': '!', '8': '==', '9': '!=', 'A': '[]', 'C': '->',
       'D': '*', 'E': '++', 'F': '--', 'G': '-', 'H': '+', 'I': '&', 'J': '->*', 'K': '/', 'L': '%', 'M': '<', 'N': '<=', 'O': '>', 'P': '>=', 'Q': ',', 'R': '()',
       'S': '~', 'T': '^', 'U': '|', 'V': '&&', 'W': '||', 'X': '*=', 'Y': '+=', 'Z': '-=', '_0': '/=', '_1': '%=', '_2': '>>=', '_3': '<<=', '_4': '&=',
       '_5': '|=', '_6': '^=', '_U': ' new[]', '_V': ' delete[]'}.items()},
       '_7': "`vftable'", '_8': "`vbtable'", '_9': "`vcall'", '_E': "`vector deleting destructor'", '_G': "`scalar deleting destructor'",
       '_F': "`default constructor closure'", '_H': "`vector constructor iterator'", '_I': "`vector destructor iterator'", '_D': "`vbase destructor'",
       '_L': "`eh vector constructor iterator'", '_M': "`eh vector destructor iterator'", '_O': "`copy constructor closure'"}


class Bad(Exception): pass


class P:
    def __init__(s, t): s.t, s.i, s.names, s.args = t, 0, [], []
    def c(s):
        if s.i >= len(s.t): raise Bad('end of name')
        s.i += 1; return s.t[s.i - 1]
    def eat(s, x):
        if s.t.startswith(x, s.i): s.i += len(x); return True
    def num(s):
        neg = s.eat('?'); c = s.c()
        if c.isdigit(): v = int(c) + 1
        else:
            v = 0
            while c != '@':
                if not 'A' <= c <= 'P': raise Bad('number')
                v = v * 16 + ord(c) - 65; c = s.c()
        return -v if neg else v
    def ident(s):
        c = s.c()
        if c.isdigit():
            if int(c) >= len(s.names): raise Bad('name back-reference')
            return s.names[int(c)]
        if c == '?':
            if s.eat('$'):
                sv = s.names, s.args; s.names, s.args = [], []
                n = s.ident(); a = []
                while not s.eat('@'): a.append(str(s.num()) if s.eat('$0') else show(s.type()))
                s.names, s.args = sv; n = f"{n}<{','.join(a)}{' ' if a and a[-1][-1] == '>' else ''}>"
            else: raise Bad('nested name')                    # local scopes do not occur in this corpus
        else:
            j = s.t.index('@', s.i); n = c + s.t[s.i:j]; s.i = j + 1
        if n not in s.names and len(s.names) < 10: s.names.append(n)
        return n
    def scope(s):
        r = []
        while not s.eat('@'): r.append(s.ident())
        return r[::-1]
    def type(s, arg=False):
        b = s.i; c = s.c()
        if arg and c.isdigit():
            if int(c) >= len(s.args): raise Bad('type back-reference')
            return s.args[int(c)]
        if c in PRIM: t = ('prim', PRIM[c])
        elif c == '_':
            t = ('prim', PRIM2.get(s.c()))
            if not t[1]: raise Bad('primitive')
        elif c in 'VUT': n = s.ident(); t = ('named', c, '::'.join(s.scope() + [n]))
        elif c == 'W': k = c + s.c(); n = s.ident(); t = ('named', k, '::'.join(s.scope() + [n]))
        elif c in 'PQRSAB': t = ('ref' if c in 'AB' else 'ptr', s.target(), dict(P='', Q='const', R='volatile', S='const volatile', A='', B='volatile')[c])
        elif c == '?': cv = CV[s.c()]; t = s.type(); t = ('cv', cv, t) if cv else t
        elif c == 'Y': n = s.num(); d = [s.num() for _ in range(n)]; t = ('arr', d, s.type())
        else: raise Bad(f'type {c}')
        if arg and s.i - b > 1 and len(s.args) < 10: s.args.append(t)
        return t
    def target(s):
        c = s.c()
        if c == '6': return s.func()
        if c == '8': n = s.ident(); cls = '::'.join(s.scope() + [n]); cv = CV[s.c()]; return s.func(cv, cls)
        if c not in CV: raise Bad('pointee qualifier')
        t = s.type(); return ('cv', CV[c], t) if CV[c] else t
    def func(s, cv='', cls=None):
        cc = CC.get(s.c()); r = None if s.eat('@') else s.type(); a = []
        if not cc: raise Bad('calling convention')
        if s.eat('X'): a = [('prim', 'void')]
        else:
            while not s.eat('@'):
                if s.eat('Z'): a.append(('prim', '...')); break
                a.append(s.type(True))
        if not s.eat('Z'): raise Bad('exception specification')
        return ('func', cc, r, tuple(a), cv, cls)


def parse(name):
    s = P(name); d = dict(name=name)
    if not s.eat('?'): return dict(d, kind='c', base=name)
    if s.eat('?_C@_'):
        if s.t[-1] != '@': raise Bad('unterminated string')
        wide = s.c() == '1'; n = s.num(); j = s.t.index('@', s.i); crc = s.t[s.i:j]; txt = s.t[j + 1:-1]
        txt = re.sub(r'\?\$([A-P])([A-P])', lambda m: chr((ord(m[1]) - 65) * 16 + ord(m[2]) - 65), txt)
        txt = re.sub(r'\?(\d)', lambda m: ',/\\:. \n\t\'-'[int(m[1])], txt)
        return dict(d, kind='string', base="`string'", wide=wide, length=n, crc=crc, text=txt.rstrip('\0'))
    op = None
    if s.eat('?'):
        op = s.c()
        if op == '_': op += s.c()
        if op not in ('0', '1', 'B') and op not in OPS: raise Bad(f'operator {op}')
        base = None
    else: base = s.ident()
    sc = s.scope(); d['scope'] = sc; c = s.c()
    if op == '0': base, d['special'] = sc[-1], 'ctor'
    elif op == '1': base, d['special'] = '~' + sc[-1], 'dtor'
    elif op == 'B': base = 'operator'
    elif op: base = OPS[op]; d['special'] = 'compiler' if base[0] == '`' else 'operator'
    if c in '01234':
        t = s.type(); cv = CV[s.c()]
        if t[0] in ('ptr', 'ref'): pass                      # storage letter repeats the pointee qualifier
        elif cv: t = ('cv', cv, t)
        d.update(kind='data', access=('private', 'protected', 'public', '', '')[int(c)], static=c in '012', type=t)
    elif c in '67':
        d.update(kind='vftable', cv=CV[s.c()], access=''); d['for'] = []
        while not s.eat('@'): n = s.ident(); d['for'].append('::'.join(s.scope() + [n]))
    elif 'A' <= c <= 'Z':
        n = ord(c) - 65; acc = ('private', 'protected', 'public', '')[n // 8]; k = n % 8 // 2 if n < 24 else 1
        d.update(kind='function', access=acc, static=n < 24 and k == 1, virtual=k in (2, 3) and n < 24, thunk=k == 3 and n < 24)
        if d['thunk']: d['adjust'] = s.num()
        cv = CV[s.c()] if n < 24 and k != 1 else ''
        d['type'] = s.func(cv)
        if op == 'B': base = 'operator ' + show(d['type'][2]); d['special'] = 'conversion'
    else: raise Bad(f'storage class {c}')
    if s.i != len(name): raise Bad(f'trailing {name[s.i:]}')
    d['base'] = base; d['qual'] = '::'.join(sc + [base]); return d


def walk(t):
    """All ('named', key, name) nodes of a type."""
    if isinstance(t, tuple):
        if t and t[0] == 'named': yield t
        else:
            for x in t: yield from walk(x)


def show(t, inner=''):
    """dbghelp layout: qualifiers follow the type they apply to."""
    k = t[0]
    if k == 'prim': r = t[1]
    elif k == 'named': r = f"{KEY[t[1]]} {t[2]}"
    elif k == 'cv': return show(t[2], (t[1] + ' ' + inner).strip()) if t[2][0] not in ('ptr', 'ref') else show((t[2][0], t[2][1], t[1]), inner)
    elif k in ('ptr', 'ref'):
        x = t[1]; p = '*&'[k == 'ref'] + (' ' + t[2] if t[2] else '') + (' ' + inner if inner else '')
        if x[0] == 'func': return show(x, f"({x[1]}{' ' + x[5] + '::' if x[5] else ''}{p})")
        return show(x, f'({p})' if x[0] == 'arr' else p)
    elif k == 'arr': return show(t[2], inner + ''.join(f'[{n}]' for n in t[1]))
    elif k == 'func': return (show(t[2]) + ' ' if t[2] else '') + inner + '(' + ','.join(map(show, t[3])) + ')' + (t[4] + ' ' if t[4] else '')
    return r + (' ' + inner if inner else '')


def undname(d):
    if d['kind'] == 'c': return d['name']
    if d['kind'] == 'string': return "`string'"
    a = d['access'] + ': ' if d['access'] else ''
    if d['kind'] == 'vftable': return f"{d['cv']} {d['qual']}" + (f"{{for `{d['for'][0]}'}}" if d['for'] else '')
    if d['kind'] == 'data': return a + ('static ' if d['static'] else '') + show(d['type'], d['qual'])
    if d['thunk']: a = '[thunk]:' + a
    q = d['qual'] + (f"`adjustor{{{d['adjust']}}}' " if d['thunk'] else ''); t = d['type']
    a += ('static ' if d['static'] else '') + ('virtual ' if d['virtual'] else '')
    if d.get('special') == 'conversion': q = '::'.join(d['scope'] + [d['base']]); t = t[:2] + (None,) + t[3:]
    return a + (show(t, t[1] + ' ' + q) if t[2] is None or t[2][0] not in ('ptr', 'ref') or t[2][1][0] != 'func' else show(t[2], '')[:0] + _fret(t, q))


def _fret(t, q):                                             # function returning a pointer to function
    f = t[2][1]; return show(f, f"({f[1]}{'*' if t[2][0] == 'ptr' else '&'} {t[1]} {q}({','.join(map(show, t[3]))}))")


def decl(t, n='', keys=False):
    """C++ declarator text (east-const, unambiguous)."""
    k = t[0]; sp = ' ' + n if n and n[0] not in '[' else n
    if k == 'prim': return t[1] + sp
    if k == 'named': return (KEY[t[1]] + ' ' if keys or t[2] == '_stat' else '') + t[2] + sp
    if k == 'cv':
        x = t[2]
        if x[0] in ('ptr', 'ref'): return decl((x[0], x[1], t[1]), n, keys)
        if x[0] == 'arr': return decl(('arr', x[1], ('cv', t[1], x[2])), n, keys)
        return t[1] + ' ' + decl(x, n, keys)
    if k in ('ptr', 'ref'):
        x = t[1]; p = '*&'[k == 'ref'] + (t[2] + ' ' if t[2] else '') + n
        if x[0] == 'func': return decl(x[:1] + ('',) + x[2:], f"({x[1]} {x[5] + '::' if x[5] else ''}{p})", keys)
        return decl(x, f'({p})' if x[0] == 'arr' else p, keys)
    if k == 'arr': return decl(t[2], n + ''.join(f'[{i}]' for i in t[1]), keys)
    a = '()' if t[3] == (('prim', 'void'),) else '(' + ', '.join(decl(x, '', keys) for x in t[3]) + ')'
    f = (t[1] + ' ' if t[1] else '') + n + a + (' ' + t[4] if t[4] else '')
    return decl(t[2], f, keys) if t[2] else f


def dbghelp(names):
    b = ctypes.create_string_buffer(8192); f = ctypes.windll.dbghelp.UnDecorateSymbolName; out = {}
    for n in names: f(n.encode(), b, 8192, 0); out[n] = b.value.decode('latin1')
    return out


def llvm(names):
    exe = next(Path('C:/tools/llvm-23.1.7').glob('*/bin/llvm-undname.exe')); names = list(names)
    r = subprocess.run([str(exe)], input='\n'.join(names) + '\n', capture_output=True, text=True).stdout
    out, cur = {}, None
    for l in r.splitlines():
        if l in names and l not in out: cur = l; out[l] = ''
        elif cur and l and not out[cur]: out[cur] = l
    return out


def corpus():
    from pelib import mod, MODULES
    s = set()
    for k in MODULES:
        m = mod(k); s |= {n for _, _, n in m.exports} | {n for _, n in m.imports.values()}
    exp = {n for n in s if n[:1] == '?'}
    m = mod('pmd'); fh = m.pe.FILE_HEADER; p, n = fh.PointerToSymbolTable, fh.NumberOfSymbols; st = p + 18 * n; i = 0; coff = set()
    while i < n:
        r = m.data[p + 18 * i:p + 18 * i + 18]; nm = r[:8]
        if nm[:4] == b'\0' * 4: o = st + int.from_bytes(nm[4:], 'little'); nm = m.data[o:m.data.index(b'\0', o)]
        nm = nm.rstrip(b'\0').decode('latin1'); nm = nm[6:] if nm.startswith('__imp_?') else nm
        if nm[:1] == '?': coff.add(nm)
        i += 1 + r[17]
    return exp, coff


def check():
    exp, coff = corpus(); names = sorted(exp | coff); D, L = dbghelp(names), llvm(names); n = lambda x: re.sub(r'\s+', '', x); bad = [0, 0, 0]; res = []
    for x in names:
        try: mine = undname(parse(x))
        except Exception as e: mine = f'!! {e!r}'; bad[0] += 1
        if n(mine) != n(D[x]): bad[1] += 1; res.append((x, 'dbghelp', mine, D[x]))
        l = L.get(x, '<none>')
        if n(mine) != n(l) and not (parse(x)['kind'] == 'string' and l.startswith('"')): bad[2] += 1; res.append((x, 'llvm', mine, l))
    neg = 0                                                  # negative control: truncations and single-character damage must not parse to the same text
    for x in names:
        for y in (x[:-1], x[:-2], x[:len(x) // 2]):
            try: parse(y); neg += 1
            except Exception: pass
    print(f'names {len(names)} (modules {len(exp)}, pmd COFF {len(coff)}); parse failures {bad[0]}; disagree dbghelp {bad[1]}, llvm {bad[2]}; truncated names accepted {neg}/{3 * len(names)}')
    for r in res: print('  ', *r, sep=' | ')
    return bad


if __name__ == '__main__':
    if sys.argv[1:] == ['--check']: check()
    else:
        for a in sys.argv[1:]: d = parse(a); print(json.dumps(d)); print(undname(d))
