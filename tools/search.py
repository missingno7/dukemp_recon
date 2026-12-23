"""Automatic search for the source spelling of one nearly matching C++ function (a hit is a candidate: tools/lane.py check decides after integration).

  python -I tools/search.py MODULE RVA FILE.cpp [-f NAME] [--minutes 1] [--jobs 8] [-o OUT.cpp]
  python -I tools/search.py --all DIR|FILE... [--minutes 1] [--jobs 8] [--table OUT.txt] [--found DIR]     near misses one after another; address from the first comments or the file name
  python -I tools/search.py --plant 30 [--seed 1] [--parallel 4] [--jobs 2]                                test: damages accepted functions and searches the way back
  python -I tools/search.py --prove 300 [--seed 1]                                                         test: isolated function + precompiled header against the normal build

FILE is a unit, a class file, or only the function (then the unit named in its comments, or the file of its class, gives the rest). Only the body of NAME changes and only in memory;
the best text goes to build/x/search_<module>_<rva>.cpp (-o). Nothing in src/ is written. NAME: method, Class::method or decorated name.
How: every edit of edits() is a spelling a programmer could have written and keeps the behaviour (reads, writes and calls are compared before anything moves; types come from the
compiler's own error messages). Edits of the best texts are compiled in batches: own translation unit, precompiled header, many files per run of cl. Score 0 = equal code.
Parser and climbing after ai_decomp matchkit/search (csyntax.py, auto.py, climb.py).
"""
import collections, ctypes, difflib, functools, hashlib, itertools, json, math, os, pickle, random, re, shutil, struct, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, match, pelib
from coff import Obj
ROOT = cc.ROOT.resolve()
BELOW_NORMAL = 0x4000

# ---- syntax: one function body as a tree whose nodes keep their place in the text

TOK = re.compile(r'''\s+|(?P<num>(?:0[xX][0-9a-fA-F]+|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?)[uUlLfF]*)|(?P<id>(?:::\s*)?[A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)*)|(?P<str>L?"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')|(?P<op>->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\.\.\.|[^\s\w])''', re.X)
BIN = [('||',), ('&&',), ('|',), ('^',), ('&',), ('==', '!='), ('<', '>', '<=', '>='), ('<<', '>>'), ('+', '-'), ('*', '/', '%')]
PREC = {o: i + 3 for i, os_ in enumerate(BIN) for o in os_}
BASIC = {'int', 'char', 'short', 'long', 'float', 'double', 'unsigned', 'signed', 'void', 'bool', 'struct', 'union', 'const', 'enum', 'static', 'extern', 'volatile', 'class', 'register', '__int64', 'typedef'}
ASSIGN = {'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>='}
FLIP = {'<': '>', '>': '<', '<=': '>=', '>=': '<=', '==': '==', '!=': '!='}
NEG = {'<': '>=', '>': '<=', '<=': '>', '>=': '<', '==': '!=', '!=': '=='}
JUMP = {'return', 'break', 'continue', 'goto', 'label', 'raw'}
NUMERIC = {'float', 'double', 'int', 'unsigned int', 'bool', 'char', 'unsigned char', 'short', 'unsigned short', 'long', 'unsigned long', 'signed char', 'enum'}
VEC = {'vec3_t', 'vec4_t', 'quat_t'}


def mask(t, pp=True):
    """comments, string contents and (pp) preprocessor lines as blanks of the same length"""
    blank = lambda m: re.sub(r'[^\n]', ' ', m[0])
    t = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', lambda m: blank(m) if m[0][0] == '/' else m[0][0] + ' ' * (len(m[0]) - 2) + m[0][-1], t, flags=re.S)
    return re.sub(r'(?m)^[ \t]*#(?:[^\n]*\\\n)*[^\n]*$', blank, t) if pp else t


class N:
    """kind, operator / name / type, start, end, children, extra"""
    __slots__ = ('k', 'op', 'a', 'b', 'c', 'x', 'up')
    def __init__(s, k, op, a, b, c=(), x=None): s.k, s.op, s.a, s.b, s.c, s.x, s.up = k, op, a, b, list(c), x, None
    def walk(s):
        yield s
        for c in s.c: yield from c.walk()


class Parser:
    def __init__(s, text, start, types):
        m = re.sub(r'/\*.*?\*/|//[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.S); m = re.sub(r'(?m)^[ \t]*#.*$', lambda q: ' ' * len(q[0]), m)
        s.t, s.types, s.i = text, types, 0; s.toks = [(q.lastgroup, q[0], q.start(), q.end()) for q in TOK.finditer(m, start) if q.lastgroup] + [('', '', len(text), len(text))] * 6
    def peek(s, k=0): return s.toks[s.i + k][1] if s.i + k < len(s.toks) else ''
    def kind(s, k=0): return s.toks[s.i + k][0] if s.i + k < len(s.toks) else ''
    def next(s): s.i += 1; return s.toks[s.i - 1]
    def pos(s): return s.toks[s.i][2]
    def last(s): return s.toks[s.i - 1][3]
    def need(s, w):
        if s.peek() != w: raise ValueError(f'expected {w}, got {s.peek()!r} at {s.pos()}')
        return s.next()
    def skip(s):
        """over one bracketed group"""
        d = 0
        while True:
            x = s.next()[1]; d += (x in ('(', '[', '{')) - (x in (')', ']', '}'))
            if not x: raise ValueError('end of text')
            if d == 0: return
    def istype(s, k=0): return s.kind(k) == 'id' and (s.peek(k) in s.types or s.peek(k) in BASIC)

    def block(s):
        a = s.need('{')[2]; out = []
        while s.peek() != '}':
            if not s.peek(): raise ValueError('end of text')
            i = s.i
            try: out.append(s.stmt())
            except (ValueError, IndexError):                      # unknown construct: opaque, nothing moves over it
                s.i = i; b = s.pos()
                while s.peek() not in (';', '}', ''): s.skip() if s.peek() in ('(', '[', '{') else s.next()
                if s.peek() == ';': s.next()
                if s.i == i: raise
                out.append(N('raw', '', b, s.last()))
        s.next(); return N('block', '', a, s.last(), out)

    def isdecl(s):
        """length of the type before the first declarator, or 0"""
        j = 0
        while s.peek(j) in ('const', 'static', 'extern', 'register', 'volatile'): j += 1
        if s.peek(j) in ('struct', 'class', 'union', 'enum') and s.kind(j + 1) == 'id': j += 2
        elif s.peek(j) in BASIC:
            while s.peek(j) in BASIC: j += 1
        elif s.kind(j) == 'id' and s.peek(j) not in ('return', 'delete', 'new', 'throw', 'else', 'sizeof', 'this', 'goto', 'case'):
            j += 1
            if s.peek(j) == '<' and s.istype(j - 1):
                while s.peek(j) not in ('>', ';', ''): j += 1
                j += 1
                if s.peek(j)[:2] == '::': j += 1
        else: return 0
        while s.peek(j) == 'const': j += 1
        k = j
        while s.peek(k) in ('*', '&', 'const'): k += 1
        return j if s.kind(k) == 'id' and s.peek(k + 1) in ('=', ';', ',', '[', '(') and (k == j or s.istype(j - 1) or s.peek(k + 1) != '(') else 0

    def decl(s):
        a = s.pos(); n = s.isdecl(); s.i += n; ty = s.t[a:s.last()]; items = []
        while True:
            b = s.pos(); ptr = ''
            while s.peek() in ('*', '&', 'const'): ptr += s.next()[1]
            nm = s.next(); arr = s.pos(); c = []; x = ''
            while s.peek() == '[': s.skip()
            arr = s.t[nm[3]:s.last()]
            if s.peek() == '=':
                s.next()
                if s.peek() == '{': q = s.pos(); s.skip(); c = [N('init', '', q, s.last())]
                else: c = [s.assign()]
                x = '='
            elif s.peek() == '(':
                s.next(); x = '('
                while s.peek() != ')':
                    c.append(s.assign())
                    if s.peek() == ',': s.next()
                s.next()
            items.append(N('item', nm[1], b, s.last(), c, (ptr, arr, x)))
            if s.peek() == ',': s.next(); continue
            return N('decl', ty, a, s.last(), items)

    def stmt(s):
        w, a = s.peek(), s.pos()
        if w == '{': return s.block()
        if w == ';': s.next(); return N('empty', '', a, s.last())
        if w in ('if', 'while', 'switch'):
            s.next(); s.need('('); c = s.expr(); s.need(')'); k = [c, s.stmt()]
            if w == 'if' and s.peek() == 'else': s.next(); k.append(s.stmt())
            return N(w, '', a, s.last(), k)
        if w == 'for':
            s.next(); s.need('('); p = []
            for e in (';', ';', ')'):
                p.append(N('none', '', s.pos(), s.pos()) if s.peek() == e else s.decl() if not p and s.isdecl() else s.expr()); s.need(e)
            b = s.stmt(); return N('for', '', a, s.last(), [*p, b])
        if w == 'do':
            s.next(); b = s.stmt(); s.need('while'); s.need('('); c = s.expr(); s.need(')'); s.need(';'); return N('do', '', a, s.last(), [c, b])
        if w in ('case', 'default'):
            while s.next()[1] != ':': pass
            return N('label', w, a, s.last())
        if s.kind() == 'id' and s.peek(1) == ':' and s.peek(2) != ':': s.next(); s.next(); return N('label', '', a, s.last())
        if w in ('break', 'continue', 'goto'):
            while s.next()[1] != ';': pass
            return N(w, '', a, s.last())
        if w == 'return':
            s.next(); k = [] if s.peek() == ';' else [s.expr()]; s.need(';'); return N('return', '', a, s.last(), k)
        if w in ('try', 'catch', '__try', '__asm', '__finally', '__except', 'typedef', 'throw', 'asm'): raise ValueError(w)
        if s.isdecl(): d = s.decl(); s.need(';'); d.b = s.last(); return d
        e = s.expr(); s.need(';'); return N('expr', '', a, s.last(), [e])

    def expr(s):
        a = s.assign()
        while s.peek() == ',': s.next(); b = s.assign(); a = N('bin', ',', a.a, b.b, [a, b])
        return a
    def assign(s):
        l = s.cond()
        if s.peek() in ASSIGN: op = s.next()[1]; r = s.assign(); return N('assign', op, l.a, r.b, [l, r])
        return l
    def cond(s):
        c = s.binary(0)
        if s.peek() != '?': return c
        s.next(); x = s.expr(); s.need(':'); y = s.assign(); return N('cond', '', c.a, y.b, [c, x, y])
    def binary(s, lv):
        if lv == len(BIN): return s.unary()
        l = s.binary(lv + 1)
        while s.peek() in BIN[lv]: op = s.next()[1]; r = s.binary(lv + 1); l = N('bin', op, l.a, r.b, [l, r])
        return l
    def iscast(s):
        if s.peek() != '(': return False
        j = 1; n = 0
        while s.kind(j) == 'id' and s.peek(j) not in ('this', 'sizeof', 'new'): j += 1; n += 1
        if not n: return False
        st = 0
        while s.peek(j) in ('*', '&'): j += 1; st += 1
        if s.peek(j) != ')': return False
        return s.istype(1) or s.kind(j + 1) in ('id', 'num', 'str') or st and s.kind(j + 1) in ('id', 'num', 'str') or n > 1 or n == 1 and st and s.peek(j + 1) in ('(', '&')
    def unary(s):
        w, a = s.peek(), s.pos()
        if s.iscast():
            s.skip(); ty = s.t[a + 1:s.last() - 1].strip(); e = s.unary(); return N('cast', ty, a, e.b, [e])
        if w in ('-', '+', '!', '~', '*', '&', '++', '--'): s.next(); e = s.unary(); return N('un', w, a, e.b, [e])
        if w == 'sizeof':
            s.next(); s.skip() if s.peek() == '(' else s.unary(); return N('num', 'sizeof', a, s.last())
        if w == 'delete':
            s.next()
            if s.peek() == '[': s.skip()
            e = s.unary(); return N('un', 'delete', a, e.b, [e])
        if w == 'new':
            s.next()
            while s.kind() == 'id' or s.peek() == '*': s.next()
            c = []
            if s.peek() == '(':
                s.next()
                while s.peek() != ')':
                    c.append(s.assign())
                    if s.peek() == ',': s.next()
                s.next()
            elif s.peek() == '[': s.next(); c.append(s.expr()); s.need(']')
            return N('new', '', a, s.last(), c)
        return s.postfix()
    def postfix(s):
        g, w, a, b = s.next()
        if w == '(': e = s.expr(); s.need(')'); n = N('paren', '', a, s.last(), [e])
        elif g in ('id', 'num', 'str') and w not in ('else', 'case', 'return', 'operator'):
            n = N(g, w, a, b)
            while g == 'str' and s.kind() == 'str': n.b = s.next()[3]
            if w in ('static_cast', 'reinterpret_cast', 'const_cast', 'dynamic_cast'): raise ValueError(w)
        else: raise ValueError(f'unexpected {w!r} at {a}')
        while True:
            w = s.peek()
            if w == '[': s.next(); e = s.expr(); s.need(']'); n = N('index', '', a, s.last(), [n, e])
            elif w == '(':
                s.next(); k = [n]
                while s.peek() != ')':
                    k.append(s.assign())
                    if s.peek() == ',': s.next()
                    elif s.peek() != ')': raise ValueError(f'argument at {s.pos()}')
                s.next(); n = N('call', '', a, s.last(), k)
            elif w in ('.', '->'):
                s.next()
                if s.peek() == '~' or s.kind() != 'id': raise ValueError('member')
                f = s.next(); n = N('field', f[1], a, f[3], [n], w)
            elif w in ('++', '--'): s.next(); n = N('post', w, a, s.last(), [n])
            else: return n


def items(t, start=0):
    """[(is a function definition, start, end, head)] of the file level"""
    m = mask(t); i = start; n = len(m); out = []
    while i < n:
        while i < n and m[i] in ' \t\r\n;}': i += 1
        if i >= n: break
        a = i; d = 0; brace = None; func = False
        while i < n:
            c = m[i]
            if c == '{' and d == 0 and brace is None:
                h = m[a:i].strip()
                if re.fullmatch(r'extern\s*"\s*"|namespace\s*\w*', h): i += 1; a = None; break
                brace = i; func = bool(re.search(r'\)\s*(const)?$', h)) and not re.match(r'(class|struct|enum|union|typedef)\b[^()]*$', h) and not re.search(r'=[^(]*$', re.sub(r'operator\s*\S+?\s*\(|\([^()]*\)', '', h))
            if c in '({[': d += 1
            elif c in ')}]':
                d -= 1
                if d == 0 and c == '}' and func: i += 1; break
            elif c == ';' and d == 0: i += 1; break
            i += 1
        if a is not None: out.append((func, a, i, m[a:brace if brace is not None else i], brace))
    return out


def title(head):
    """qualified name of a function definition"""
    head = re.sub(r'__declspec\s*\([^()]*\)', '', head); m = re.search(r'((?:\w+\s*::\s*)*(?:operator\s*(?:\(\s*\)|[^\s\w(]+|\w[\w\s*]*)|~?\w+))\s*\(', head); return re.sub(r'\s+', '', m[1]) if m else ''


# ---- the original, one compiled function, score

REG = re.compile(r'\b(?:e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp|st\(\d\))\b'); SLOT = re.compile(r'\[esp(?: [+-] \w+)?\]|\[esp \+ (?=r)')


def capstone_():
    import capstone
    return capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def split(data, rel, frame):
    """[(shape, exact text, target)]; registers and stack slots are not part of the shape. rel: {offset: target}"""
    z = bytearray(data); tab = [o for o in rel if o + 4 in rel and o + 8 in rel]; out = []
    for o in rel: z[o:o + 4] = bytes(4)
    if tab: z = z[:min(tab)]
    at = sorted(rel); k = 0
    for ad, size, mn, op in split.md.disasm_lite(bytes(z), 0):
        while k < len(at) and at[k] < ad: k += 1
        t = rel[at[k]] if k < len(at) and at[k] < ad + size else 0
        if op[:1].isdigit() and (mn[0] == 'j' or mn == 'call'): op = ''
        s = REG.sub('r', SLOT.sub('[S]', op))
        if frame: s = re.sub(r'\[r - \w+\]', '[S]', s)
        out.append((f'{mn} {s}', f'{mn} {op}', t))
    return out
split.md = None


@functools.lru_cache(None)
def original(module, rva):
    """(bytes with zeroed addresses, {offset: target rva}, instructions, framed)"""
    from odis import MD
    split.md = split.md or capstone_(); m = pelib.mod(module); size = match.extents(module)[rva]; raw = pelib.compiled(module, rva, size)[0]; rel = {r - rva: m.u32(r) - m.base for r in m.relocs_in(rva, rva + size)}
    for i in MD.disasm(raw, 0):
        if i.size == 5 and (i.mnemonic == 'call' or i.mnemonic == 'jmp' and not 0 <= i.operands[0].imm < size): rel[i.address + 1] = (i.operands[0].imm + rva) & 0xffffffff
        elif not m.relocs:                                          # the EXE has no .reloc
            for o in i.operands:
                v = (o.imm if o.type == 2 else o.mem.disp if o.type == 3 else 0) & 0xffffffff
                if m.base + 0x1000 <= v < m.base + m.size and i.mnemonic[0] != 'j':
                    k = i.bytes.rfind(v.to_bytes(4, 'little')); k >= 0 and rel.setdefault(i.address + k, v - m.base)
            if not m.relocs and i.mnemonic == 'jmp' and i.operands[0].type == 3 and i.operands[0].mem.scale == 4:   # its jump table
                k = i.operands[0].mem.disp - m.base - rva
                while 0 < k <= size - 4 and 0 <= m.u32(rva + k) - m.base - rva < size: rel[k] = m.u32(rva + k) - m.base; k += 4
    a = bytearray(raw); fr = raw[:3] == b'\x55\x8b\xec'
    for q in rel: a[q:q + 4] = bytes(4)
    return bytes(a), rel, split(raw, rel, fr), fr


@functools.lru_cache(None)
def addresses(module):
    d = {n: r for n, (r, _) in match.known(module).items()}
    for k, v in json.loads(match.ROOT.joinpath('config/accepted.json').read_text()).items():
        if k.startswith(module + ':'): d.setdefault(v['name'], int(k.split(':')[1], 16))
    return d


def codes(obj):
    """{decorated name: (section, start, end)} in the order of the object"""
    out = {}
    for s in obj.sections:
        if s.name.startswith('.text'):
            h = sorted((y for y in obj.symbols.values() if y.section == s.index and y.type == 0x20), key=lambda y: y.value)
            for i, y in enumerate(h): out[y.name] = s, y.value, h[i + 1].value if i + 1 < len(h) else len(s.data)
    return out


def judge(obj, name, module, rva, table=None):
    """dict(key, score, diff, agree, equal, size) of function `name` against the original"""
    c = (table or codes(obj)).get(name)
    if not c: return None
    s, lo, hi = c; d = bytearray(s.data[lo:hi]); raw, orel, A, fr = original(module, rva); m = pelib.mod(module); have = addresses(module); rel = {}; tag = []; wrong = 0
    n = len(d)
    while n > len(raw) and d[n - 1] in (0x90, 0xcc): n -= 1
    for q in s.relocs:
        o = q.off - lo
        if not 0 <= o < n: continue
        y = obj.symbols[q.sym]; add, = struct.unpack_from('<I', d, o); t = None; yn = y.name
        if yn == '__except_list' or yn == '__fltused': continue
        if y.section == s.index and lo <= y.value < hi and y.type != 0x20: t = rva + y.value - lo
        elif yn in have: t = (have[yn] + add) & 0xffffffff
        elif y.section > 0 and re.match(r'__real@|\?\?_C@|\$SG', yn): z = obj.sections[y.section - 1]; e = z.data[y.value:].split(b'\0')[0] + b'\0' if yn[0] != '_' else z.data[y.value:y.value + (4 if '@4@' in yn else 8)]; t = e
        rel[o] = t; tag.append((o, t if isinstance(t, bytes) else re.sub(r'zz\d+_', '', re.sub(r'\$[A-Z]*\d+', '$', yn)), add)); d[o:o + 4] = bytes(4)
    d = bytes(d[:n]); key = hashlib.md5(d + repr(tag).encode()).hexdigest()
    if key in judge.memo: return judge.memo[key]
    def same(t, r): return t is None or r is None or (m.read(r, len(t)) == t if isinstance(t, bytes) else t == r)
    diff = sum(map(int.__ne__, raw, d)) + abs(len(raw) - n)
    wrong = sum(1 for o, t in rel.items() if o in orel and not same(t, orel[o])) if len(raw) == n and not diff else 0
    equal = len(raw) == n and not diff and set(rel) == set(orel) and not wrong
    B = split(d, rel, fr); cost = agree = 0
    sm = difflib.SequenceMatcher(None, [x[0] for x in A], [x[0] for x in B], False)
    for tg, i, j, k, l in sm.get_opcodes():
        if tg == 'equal':
            for p, q in zip(A[i:j], B[k:l]):
                ok = p[1] == q[1]; agree += ok; cost += 0 if ok else 1
                if q[2] != 0 and p[2] != 0 and not same(q[2], p[2]): cost += 3
        else: x, y = j - i, l - k; cost += 5 * min(x, y) + 4 * abs(x - y)
    r = dict(key=key, score=0 if equal else round(cost + 3 * wrong + min(diff, 900) / 1000 + .001, 3), diff=diff, agree=agree / max(len(A), len(B), 1), equal=equal, size=n)
    judge.memo[key] = r; return r
judge.memo = {}


# ---- compiling: a context is one function in its unit

def cl(d, args, include, timeout=120):
    r = subprocess.run([str(cc.TREE / 'VC98/BIN/CL.EXE'), '/nologo', '/c', *args], cwd=d, env=cc.env(d, cc.TREE, include), capture_output=True, text=True, errors='replace', stdin=subprocess.DEVNULL, creationflags=BELOW_NORMAL, timeout=timeout)
    return r.returncode, r.stdout + r.stderr


@functools.lru_cache(64)
def context(p): return pickle.loads(Path(p).read_bytes())


def compile_many(C, texts, extra=()):
    """[(object bytes or None, messages)] for texts of the function"""
    d = Path(tempfile.mkdtemp(dir=C['dir']))
    try:
        fs = [f'v{i}.cpp' for i in range(len(texts))]
        for f, t in zip(fs, texts): (d / f).write_text(C['head'] + C['before'] + t + C['after'], encoding='latin1')
        _, log = cl(d, [*C['flags'], *(['-Yupre.h', f"-Fp{C['dir']}/pre.pch"] if C['pch'] else []), *extra, *fs], C['include'])
        part = dict.fromkeys(fs, ''); cur = fs[0]
        for l in log.splitlines():
            if l.strip() in part: cur = l.strip()
            else: part[cur] += l + '\n'
        return [((d / f).with_suffix('.obj').read_bytes() if (d / f).with_suffix('.obj').exists() else None, part[f]) for f in fs]
    finally: shutil.rmtree(d, ignore_errors=True)


COPIES = 64


def compile_pack(C, bodies):
    """[(COFF object, its functions, messages) or None]: all bodies as renamed copies of the function in one translation unit. A copy with an error is left out and the rest compiled again"""
    k = C['pack']; d = Path(tempfile.mkdtemp(dir=C['dir'])); live = list(range(len(bodies))); out = [None] * len(bodies)
    try:
        for _ in range(5):
            t = C['head'] + C['before'] + k['proto'] + ''.join(f'\n#line 1 "zz{i}.q"\n{k["pre"]}zz{i}_{k["name"]}{k["post"]}{bodies[i]}\n' for i in live) + '#line 1 "rest.q"\n' + C['after']; (d / 'v.cpp').write_text(t, encoding='latin1')
            _, log = cl(d, [*C['flags'], *(['-Yupre.h', f"-Fp{C['dir']}/pre.pch"] if C['pch'] else []), 'v.cpp'], C['include']); bad = {int(x) for x in re.findall(r'(?m)^zz(\d+)\.q\(\d+\) : (?:fatal )?error', log)}
            if (d / 'v.obj').exists():
                o = Obj((d / 'v.obj').read_bytes()); c = codes(o); by = {int(m[1]): n for n in c if (m := re.match(r'[?_@]*zz(\d+)_', n))}; w = collections.defaultdict(str)
                for i, x in re.findall(r'(?m)^zz(\d+)\.q\(\d+\) : (warning [^\n]*)', log): w[int(i)] += x + '\n'
                for i in live:
                    if i in by: out[i] = o, c, by[i], w[i]
                return out
            live = [i for i in live if i not in bad]
            if not bad or not live: return out
        return out
    finally: shutil.rmtree(d, ignore_errors=True)


def verdict(o, c, name, log, C):
    try: r = judge(o, name, C['module'], C['rva'], c)
    except (ValueError, struct.error): return None
    return r and {**r, 'warn': len(set(re.findall(r"C4700: [^\n]*'(\w+)'", log))) + len(set(re.findall(r"C4101: '(\w+)'", log)))}


def work(p, texts, pack=True):
    """in a worker process: results of judge() or None"""
    C = context(p); k = C.get('pack')
    try:
        if k and pack: return [g and verdict(*g[:3], g[3], C) for i in range(0, len(texts), COPIES) for g in compile_pack(C, [t[k['brace']:] for t in texts[i:i + COPIES]])]
        return [verdict(z := Obj(o), codes(z), C['name'], log, C) if o else None for o, log in compile_many(C, texts)]
    except (OSError, subprocess.TimeoutExpired): return [None] * len(texts)


def calm():
    ctypes.windll.kernel32.SetPriorityClass(ctypes.c_void_p(-1), BELOW_NORMAL)


def scratch():
    """private directory of this run; what killed runs left behind goes away"""
    top = Path(tempfile.gettempdir()) / 'dukemp_search'; top.mkdir(exist_ok=True)
    for x in top.iterdir():
        h = x.name.split('_')[0]; k = ctypes.windll.kernel32; p = k.OpenProcess(0x1000, False, int(h)) if h.isdigit() else 0
        if p: k.CloseHandle(p)
        elif time.time() - x.stat().st_mtime > 60: shutil.rmtree(x, ignore_errors=True)
    return Path(tempfile.mkdtemp(prefix=f'{os.getpid()}_', dir=top))


INC = re.compile(r'(?m)^[ \t]*#[ \t]*include[ \t]*["<]([^">]+)[">]')


@functools.lru_cache(None)
def header(p): return Path(p).read_text(encoding='latin1') if os.path.isfile(p) else None


def closure(text, dirs):
    """{path: text} of all project headers a text includes"""
    seen, todo = {}, [(text, dirs[0])]
    while todo:
        t, here = todo.pop()
        for n in INC.findall(t):
            for d in (here, *dirs):
                p = os.path.normpath(os.path.join(d, n)); h = header(p)
                if h is not None:
                    if p not in seen: seen[p] = h; todo.append((h, os.path.dirname(p)))
                    break
    return seen


@functools.lru_cache(None)
def units(tree):
    U = {}
    for p in (tree / 'config').glob('units*.json'):
        for u in json.loads(p.read_text())['units']: U[u['module'], u['src']] = u
    return U


class Fail(Exception): pass


OPS = {'?4': 'operator=', '?8': 'operator==', '?9': 'operator!=', '?A': 'operator[]', '?D': 'operator*', '?H': 'operator+', '?G': 'operator-', '?K': 'operator/', '?R': 'operator()', '?X': 'operator*=', '?Y': 'operator+=', '?Z': 'operator-=', '?_0': 'operator/='}


def plain(n):
    """source name of a decorated name"""
    n = n.split('|')[-1]; m = re.match(r'\?(\?_?\w)?((?:\w+@)*)@', n)
    if n[0] != '?' or not m: return n[1:].split('@')[0] if n[0] == '_' and n[1:2] != '_' else n
    q = [x for x in m[2].split('@') if x]; o = m[1]
    if o and o not in ('?0', '?1') + tuple(OPS): return n
    return '::'.join(q[1:][::-1] + q[:1]) if not o else '::'.join(q[::-1] + [q[0] if o == '?0' else '~' + q[0] if o == '?1' else OPS[o]])


class Target:
    """the function in its unit: whole text, its definition, an isolated translation unit that gives the same code"""
    def __init__(s, module, rva, file, name='', top=None, text=None, before=()):
        s.module, s.rva, s.file, s.top = module, rva, Path(file).resolve(), top; t = text if text is not None else s.file.read_text(encoding='latin1'); s.input = t.replace('\r\n', '\n')
        s.tree = next((q for q in s.file.parents if (q / 'config').is_dir() and (q / 'src').is_dir() and (q / 'tools').is_dir()), ROOT); s.sub = name; s.before = before
        if rva not in match.extents(module): raise Fail(f'{module} has no function at {rva:#x}')
        s.little = ''
        if module not in ('duke_base', 'prism3d', 'p3shared') and (s.tree / 'src/include/plugins/byte_order.h').exists():          # readers of data files: the conversions of byte_order.h may be used
            s.little = '#include "plugins/byte_order.h"\n'
            if INC.search(s.input): s.input = s.with_little(s.input)
        s.host()
        if len(s.input) > 400000: raise Fail('file too large')
        s.isolate()

    def with_little(s, t):
        h = list(re.finditer(r'(?m)^[ \t]*#[ \t]*include[^\n]*\n', t)); first = min([q[1] for q in items(t) if q[0]] or [len(t)]); h = [q for q in h if q.end() <= first]
        if 'plugins/byte_order.h' in t: s.little = ''
        return t[:h[-1].end()] + s.little + t[h[-1].end():] if h else t

    def pick(s, defs, name):
        name = plain(name)
        for f in (lambda q: q == name, lambda q: q.endswith('::' + name), lambda q: name in q):
            r = [d for d in defs if f(title(d[3]))]
            if r: return r
        return []

    def host(s):
        """whole text of the unit with the function in it: s.text, s.span; the input itself or the unit it belongs to"""
        defs = [d for d in items(s.input) if d[0]]
        if not defs: raise Fail('no function definition in the file')
        known = {r: n for n, r in addresses(s.module).items()}.get(s.rva, '')
        if s.sub: c = s.pick(defs, s.sub)
        else: c = defs if len(defs) == 1 else s.pick(defs, known) or s.pick(defs, f'{s.rva:x}') or defs[-1:]
        if not c: raise Fail(f"no function '{s.sub}'; the file has " + ', '.join(title(d[3]) for d in defs)[:600])
        s.title = title(c[0][3]); s.src = s.file; t = s.input; s.shift = 0
        rel = s.file.relative_to(s.tree).as_posix() if s.file.is_relative_to(s.tree) else ''
        if (s.module, rel) not in units(s.tree) and not INC.search(t):
            m = re.search(r'\bsrc/[\w/.]+\.(?:cpp|c)\b', '\n'.join(t.split('\n')[:8])); cls = s.title.split('::')[0] if '::' in s.title else ''; q = s.tree / m[0] if m else None
            if q is None or not q.exists(): q = next(iter(s.tree.glob(f'src/*/classes/{cls}.cpp')), None) if cls else None
            if q is None or not q.exists():
                own = [s.tree / f for (mm, f) in units(s.tree) if mm == s.module and f.endswith('.cpp')]; pat = re.compile(rf'\b{cls}::~?\w+\(' if cls else rf'\b{re.escape(s.title)}\s*\(')
                hit = sorted(((len(pat.findall(p.read_text(encoding='latin1'))), p) for p in own if p.exists()), key=lambda x: -x[0]); q = hit[0][1] if hit and hit[0][0] else None
            if q is None: raise Fail('only a function: no unit found for it (name src/... in the first comment)')
            u = q.read_text(encoding='latin1').replace('\r\n', '\n'); u = s.with_little(u) if s.little else u; mine = {(title(d[3]), re.sub(r'\s+', '', d[3])) for d in defs}; at = len(u)
            for f, a, b, h, _ in reversed(items(u)):                                                  # definitions the file brings along replace those of the unit
                if f and ((title(h), re.sub(r'\s+', '', h)) in mine or title(h) == s.title and sum(title(d[3]) == s.title for d in items(u) if d[0]) == 1): u = u[:a] + u[b:]; at = a
            s.src = q; s.shift = at + 1; t = u[:at] + '\n' + s.input + '\n' + u[at:]; rel = q.relative_to(s.tree).as_posix()
        if s.before:                                                  # functions that must stand in front of the target
            d = [q for q in items(t) if q[0]]; me = next(q for q in d if q[1] == c[0][1] + s.shift); mv = []; x = ''
            for w in s.before:
                if w.endswith('.cpp'):                               # a near miss file: its functions, in place of those of the unit
                    f = Path(w).read_text(encoding='latin1').replace('\r\n', '\n'); z = [q for q in items(f) if q[0]]; have = {re.sub(r'\s+', '', q[3]) for q in z}
                    x += ''.join(f[q[1]:q[2]] + '\n\n' for q in z); mv += [q for q in d if q is not me and re.sub(r'\s+', '', q[3]) in have]
                else: q = s.pick([q for q in d if q is not me], w)[:1]; x += ''.join(t[g[1]:g[2]] + '\n\n' for g in q); mv += q
            mv = [q for i, q in enumerate(mv) if q not in mv[:i]]; front = sum(q[2] - q[1] for q in mv if q[1] < me[1])
            for q in sorted(mv, key=lambda q: -q[1]): t = t[:q[1]] + t[q[2]:]
            at = me[1] - front; t = t[:at] + x + t[at:]; s.moved = len(x) - front; c = [(1, me[1] + s.moved - s.shift, me[2] + s.moved - s.shift, me[3], 0)]
        s.text = t; s.rel = rel; s.cands = [(a + s.shift, b + s.shift) for _, a, b, _, _ in c]
        u = units(s.tree).get((s.module, rel), {}); s.flags = match.PROFILES['exe' if s.module == 'prism3d' else u.get('profile', 'dll')] + (u['flags'] if 'flags' in u else [] if u or s.module == 'prism3d' else ['-GX'])
        s.include = [str(s.src.parent), str(s.file.parent), str(s.tree / 'src'), str(s.tree / 'src/include')]

    def full(s, text=None):
        """the whole file compiled the ordinary way"""
        try: return Obj(cc.build(s.text if text is None else text, s.flags, include=s.include, name=s.src.name))
        except cc.CompileError as e: raise Fail('the file does not compile: ' + ' / '.join(l for l in str(e).splitlines() if 'error' in l)[:500])

    def isolate(s, pack=True):
        pack = pack and not os.environ.get('SEARCH_FILES'); o = s.full(); s.note = ''; cs = list(codes(o)); short = s.title.split('::')[-1]; cls = s.title.split('::')[0] if '::' in s.title else ''
        if short == cls: pre = f'??0{cls}@'
        elif short[0] == '~': pre = f'??1{cls}@'
        elif short.startswith('operator'): pre = '??'
        else: pre = f'?{short}@{cls}'
        n = [x for x in cs if x.startswith(pre) or not cls and x in ('_' + short, short)] or [x for x in cs if short in x]
        at = addresses(s.module); right = [x for x in n if at.get(x) == s.rva]
        if not n: raise Fail(f'{s.title}: no code in the object (only expanded inline?)')
        s.name = (right or sorted(n, key=lambda x: (judge(o, x, s.module, s.rva) or {'score': 1e9})['score']))[0]
        s.real = judge(o, s.name, s.module, s.rva)
        if not s.real['equal'] and '-YX' not in s.flags:             # automatic precompiled headers (/YX, default of VC6 projects) change the code of a few functions
            old = s.flags; s.flags = [*old, '-YX']
            try: yx = judge(s.full(), s.name, s.module, s.rva)
            except Fail: yx = None
            if yx and yx['score'] < s.real['score'] - .5: s.note = f"unit flag -YX (automatic precompiled headers) helps: score {s.real['score']} -> {yx['score']}"; s.real = yx
            else: s.flags = old
        if len(s.cands) > 1:                                      # overloads: the object has them in the order of the source
            d = [q for q in items(s.text) if q[0] and title(q[3]) == s.title]; s.a, s.b = [(q[1], q[2]) for q in d][min(n.index(s.name), len(d) - 1)]
        else: s.a, s.b = s.cands[0]
        s.start = s.text[s.a:s.b]; q = closure(s.text, [str(s.src.parent), *s.include]); s.paths, s.heads = list(q), list(q.values())
        for how in ('alone', 'unit', 'whole'):
            C = s.layout(how)
            if C is None: continue
            got = work(str(C), [s.start])[0]
            if got and got['key'] == s.real['key']:
                s.ctx, s.how, s.step = str(C), how, 12
                if pack:
                    P = s.packed(context(str(C)))
                    if P and all(g and g['key'] == s.real['key'] for g in work(str(P), [s.start] * COPIES)): s.ctx, s.step = str(P), COPIES; s.how += ', copies in one unit'
                return
        raise Fail('the function in the scratch unit does not give the code of the normal build')

    def layout(s, how):
        m = mask(s.text, False); inc = [q.end() for q in re.finditer(r'(?m)^[ \t]*#[ \t]*include[^\n]*\n', m)]; it = items(s.text); first = min([a for f, a, b, h, _ in it if f] or [0]); cut = max([e for e in inc if e <= first] or [0])
        if m[:cut].count('{') != m[:cut].count('}'): cut = 0
        if how != 'whole' and not cut: how = 'alone' if how == 'alone' else 'whole'
        before, after = s.text[cut:s.a], s.text[s.b:]
        if how == 'alone':
            rest = [(f, a, b, s.text[a:z] if f else h) for f, a, b, h, z in it if a >= cut and (a, b) != (s.a, s.b)]; words = lambda x: set(re.findall(r'[A-Za-z_]\w*', x)); need = words(s.start); keep = set(); todo = True; names = {}
            for i, (f, a, b, h) in enumerate(rest):
                if f: names[i] = {title(h).split('::')[-1]} if not re.match(r'\s*(class|struct)', h) else words(h)
                elif re.match(r'(class|struct|union|enum|typedef|extern|template|using|inline)\b', h) or not re.search(r'=', h): keep.add(i)
                else: names[i] = {re.findall(r'\w+', re.sub(r'\[.*?\]', '', h.split('=')[0]))[-1]}
            need |= set().union(*(words(s.text[a:b]) for i, (f, a, b, h) in enumerate(rest) if i in keep), set())
            for q in re.findall(r'(?m)^[ \t]*#[ \t]*define(?:[^\n]*\\\n)*[^\n]*', before + after): need |= words(q)
            while todo:
                todo = [i for i, q in names.items() if i not in keep and q & need]
                for i in todo: keep.add(i); need |= words(s.text[rest[i][1]:rest[i][2]])
            parts = [[cut, s.a], [s.b, len(s.text)]]; out = []
            for lo, hi in parts:
                x = s.text[lo:hi]
                for i, (f, a, b, h) in sorted(enumerate(rest), key=lambda q: -q[1][1]):
                    if i not in keep and lo <= a < hi: x = x[:a - lo] + (h.strip() + ';' if f and '::' not in title(h) else '') + x[b - lo:]
                out.append(x)
            before, after = out
            if re.match(r'\s*(static|inline|__inline)\b', s.start): after += f'\nvoid *search_keep = (void *){s.title};\n'
        d = Path(tempfile.mkdtemp(dir=s.top)); fl = [x for x in s.flags if x != '-YX' or how == 'whole']; C = dict(dir=str(d), flags=fl, include=s.include, before=before, after=after, module=s.module, rva=s.rva, name=s.name, pch=False, head=s.text[:cut], cut=cut)
        if how != 'whole':
            (d / 'pre.h').write_text(s.text[:cut], encoding='latin1'); (d / 'pre.cpp').write_text('#include "pre.h"\n')
            r, log = cl(d, [*fl, '-Ycpre.h', '-Fppre.pch', 'pre.cpp'], s.include)
            if r: return None
            C.update(pch=True, head='#include "pre.h"\n')
        C['include'] = [str(d), *s.include]; (d / 'ctx').write_bytes(pickle.dumps(C)); return d / 'ctx'

    def packed(s, C):
        """context for renamed copies: COPIES more declarations in the class (in a private copy of its header) or free functions; None for constructors, destructors"""
        z = items(s.start)[0]; br = z[4]; h = s.start[:br]; m = list(re.finditer(r'(?:\b(\w+)\s*::\s*)?(operator\s*(?:\(\s*\)|\[\s*\]|[^\s\w(]+)|\w+)\s*(?=\()', re.sub(r'__declspec\s*\([^()]*\)', lambda q: ' ' * len(q[0]), z[3])))
        m = next((q for q in m if re.sub(r'\s+', '', q[2]) == s.title.split('::')[-1]), None)
        if not m or s.title.count('::') > 1 or m[1] == m[2] or '~' in s.title: return None
        cls = m[1]; name = m[2] if m[2][:8] != 'operator' else 'op'; pre = re.sub(r'\b(static|inline|__inline|__forceinline)\b\s*', '', h[:m.start(2)]); post = h[m.end(2):]; d = Path(tempfile.mkdtemp(dir=s.top)); P = {**C, 'dir': str(d), 'pack': dict(pre=pre, post=post, name=name, brace=br, proto='')}
        own = re.sub(rf'\b{cls}\s*::\s*$', '', pre) if cls else pre; plain_ = re.sub(r'//[^\n]*', '', post).strip(); decl = lambda i: f'{own}zz{i}_{name}{plain_};'
        if not cls: P['pack']['proto'] = s.start + '\n' if re.match(r'\s*(static|inline|__inline|__forceinline)\b', s.start) else s.start[:br].strip() + ';\n'; P['include'] = [str(d), *C['include'][1:]]
        def widen(t):
            q = re.search(rf'\b(class|struct)\s+(?:\w+\s+)?{cls}\b[^;{{}}()]*\{{', x := mask(t))
            if not q: return None
            i, n = q.end(), 1
            while n: n += (x[i] == '{') - (x[i] == '}'); i += 1
            st = 'static ' if re.search(rf'\bstatic\b[^;{{}}]*\b{re.escape(m[2])}\s*\(', x[q.end():i]) else ''; return t[:i - 1] + '\npublic:\n' + ''.join(st + decl(k) + '\n' for k in range(COPIES)) + t[i - 1:]
        head = s.text[:C['cut']]
        if cls:
            if (n := widen(C['before'])): P['before'] = n; P['include'] = [str(d), *C['include'][1:]]
            elif (n := widen(head)): head = n; P['include'] = [str(d), *C['include'][1:]]
            else:
                hit = False
                for p in s.paths:
                    p = Path(p)
                    if not p.is_relative_to(s.tree): continue
                    t = header(str(p)); n = None if hit else widen(t); hit |= bool(n); q = d / 'm' / p.relative_to(s.tree); q.parent.mkdir(parents=True, exist_ok=True); q.write_text(n or t, encoding='latin1')
                if not hit: return None
                P['include'] = [str(d), *[str(d / 'm' / Path(x).relative_to(s.tree)) for x in C['include'][1:] if Path(x).is_relative_to(s.tree)], *C['include'][1:]]
        if not C['pch']: P['head'] = head
        else:
            (d / 'pre.h').write_text(head, encoding='latin1'); (d / 'pre.cpp').write_text('#include "pre.h"\n')
            if cl(d, [*C['flags'], '-Ycpre.h', '-Fppre.pch', 'pre.cpp'], P['include'])[0]: return None
        (d / 'ctx').write_bytes(pickle.dumps(P)); return d / 'ctx'

    def file_text(s, func):
        """the input file with the function replaced"""
        k = getattr(s, 'moved', 0); t = s.input[:s.a - s.shift - k] + func + s.input[s.b - s.shift - k:]; return t if not s.little or 'LITTLE_' in t else t.replace(s.little, '', 1)
    def confirm(s, func):
        """judgement of the ordinary build of the whole file"""
        try: return judge(s.full(s.text[:s.a] + func + s.text[s.b:]), s.name, s.module, s.rva)
        except Fail: return None


# ---- what the statements of a function read, write and call; the edits

PURE = set('fabs fabsf sqrt sqrtf sin cos tan atan atan2 acos asin floor ceil abs labs vec3_dot vec3_dot_abs vec3_length_squared vec3_dist vec3_dist_squared sqrt_acc sqrt_rgh t_sin_d t_cos_d t_sin_r t_cos_r div_acc div_rgh recip_acc recip_rgh min max round_int float int bool double char unsigned'.split())
READS = set('strlen strcmp stricmp _stricmp strncmp memcmp atoi atof strchr strstr strrchr isdigit toupper tolower'.split())
OUT = set('vec3_normalize vec3_sub vec3_mag vec3_cross vec3_normalize_fast vec3_rotate vec3_mag_rgh vec3_lerp vec4_negate t_sincos_d t_sincos_r'.split())
MUT = set('set reset add sub mul div addm subm mulm divm negate scaled_add scaled_addm normalize normalize_fast minimum maximum cross_product rotate rotatem rotate_yaw rotate_yaw_rad rotate_delta lerp'.split())
PUREM = set('length length_squared dist dist_squared dp is_zero'.split())
norm = lambda x: re.sub(r'\s+', ' ', x).strip()
NOTHING = (frozenset(), frozenset(), False, False)


class Var:
    __slots__ = ('name', 'ty', 'ptr', 'arr', 'decl', 'item', 'home', 'uses', 'no')


def clash(a, b, exposed):
    if a[0] == b[0] == 'L': return a[1] == b[1] and all(x == y or x == '[]' or y == '[]' for x, y in zip(a[2], b[2]))
    if a[0] != b[0]: m, l = (a, b) if a[0] == 'M' else (b, a); return m[2][0] == '*' and l[1] in exposed
    if a[2][0] == '*' or b[2][0] == '*': return not (a[1] == b[1] and a[2][0] == b[2][0] and any(x != y and '[]' not in (x, y) for x, y in zip(a[2][1:], b[2][1:])))
    for i, x in enumerate(a[2]):
        if x in b[2] and x[0] != '[': return all(p == q or '[]' in (p, q) for p, q in zip(a[2][i:], b[2][b[2].index(x):]))
    return False


class Body:
    def __init__(s, text, types, know):
        s.t, s.types, s.know = text, types, know; it = items(text)[0]; s.brace = it[4]; s.head = text[:s.brace]
        if s.brace is None: raise ValueError('no body')
        s.tree = Parser(text, s.brace, know['types']).block(); s.vars = []; s.bind = {}; s.memo = {}; s.exposed = set(); s.names = set(re.findall(r'[A-Za-z_]\w*', text))
        h = re.sub(r'__declspec\s*\([^()]*\)', '', it[3]); q = h.find('(', h.find(title(h).split('::')[-1])); d = 0; cur = ''; ps = []
        for c in h[q:]:
            d += c == '('; d -= c == ')'
            if d == 0: ps.append(cur[1:]); break
            if c == ',' and d == 1: ps.append(cur[1:]); cur = ' '
            else: cur += c
        s.ret = norm(re.sub(r'\b(static|inline|__inline|extern|virtual|\w*_API|__fastcall|__stdcall|__cdecl|WINAPI|CALLBACK)\b|"[^"]*"', '', h[:q].rsplit(title(h).split('::')[0], 1)[0] if title(h) else h[:q]))
        sc = {}
        for p in ps:
            m = re.match(r'(.*?)([*&\s]*)\b(\w+)\s*((?:\[[^\]]*\])*)\s*$', p.strip(), re.S)
            if m and m[1].strip(): s.var(sc, m[3], m[1], m[2].replace(' ', '') + ('*' if m[4] else ''), '', None, None, s.tree)
        s.visit(s.tree, [sc], s.tree)
        for v in s.vars:
            if '&' in v.ptr or v.arr and v.item: s.exposed.add(v.no)
        for n in s.tree.walk():
            if n.k == 'un' and n.op == '&' or n.k == 'item' and '&' in n.x[0] and n.c:
                q = n.c[0]
                while q.k in ('field', 'index', 'paren', 'cast') and q.x != '->': q = q.c[0]
                if q.k == 'id' and id(q) in s.bind: s.exposed.add(s.bind[id(q)].no)
            if n.k == 'call': s.eff(n)

    def var(s, sc, name, ty, ptr, arr, decl, item, home):
        v = Var(); v.name, v.ptr, v.arr, v.decl, v.item, v.home, v.uses, v.no = name, ptr, arr, decl, item, home, [], len(s.vars); v.ty = clean(ty); s.vars.append(v); sc[name] = v; return v
    def visit(s, n, sc, home):
        if n.k == 'block': sc = sc + [{}]; home = n
        if n.k == 'decl':
            for it in n.c:
                it.up = n
                for q in it.c: q.up = it; s.visit(q, sc, home)
                v = s.var(sc[-1], it.op, n.op, it.x[0], it.x[1], n, it, home); s.bind[id(it)] = v
            return
        if n.k == 'id':
            for d in reversed(sc):
                if n.op in d: s.bind[id(n)] = d[n.op]; d[n.op].uses.append(n); break
        for c in n.c: c.up = n; s.visit(c, sc, home)

    # texts and types
    def T(s, n): return s.t[n.a:n.b]
    def S(s, n): return norm(s.t[n.a:n.b])
    def W(s, n, p):
        """text of n as operand that needs precedence p"""
        k = {'assign': 1, 'cond': 2, 'un': 13, 'cast': 13, 'new': 13}.get(n.k, PREC.get(n.op, 0) if n.k == 'bin' else 14); x = s.T(n); return x if k >= p else f'({x})'
    def ty(s, n):
        if n.k == 'paren': return s.ty(n.c[0])
        if n.k == 'num': return 'unsigned int' if n.op == 'sizeof' else 'int' if re.fullmatch(r'0[xX][\da-fA-F]+|\d+', n.op) else 'float' if n.op[-1] in 'fF' and n.op[:2].lower() != '0x' else 'unsigned int' if n.op == 'sizeof' or n.op[-1] in 'uU' else 'double'
        if id(n) in s.bind: v = s.bind[id(n)]; return v.ty + ' ' * bool(v.ptr.replace('&', '')) + v.ptr.replace('&', '').replace('const', '') + (' []' if v.arr else '')
        if n.k == 'cast': return clean(n.op)
        return s.types.get(s.S(n), '')
    def ind(s, n): i = s.t.rfind('\n', 0, n.a) + 1; return re.match(r'[ \t]*', s.t[i:])[0]

    # effects
    def loc(s, n):
        k = n.k
        if k == 'id':
            v = s.bind.get(id(n))
            if v: return ('M', v.name, ('*',)) if '&' in v.ptr else ('L', v.no, ())
            return ('M', '', (n.op,))
        if k in ('paren', 'cast'): return s.loc(n.c[0])
        if k == 'field':
            if n.x == '->': return 'M', s.S(n.c[0]), (n.op,)
            b = s.loc(n.c[0]); return b and (b[0], b[1], b[2] + (n.op,))
        if k == 'index':
            i = f'[{n.c[1].op}]' if n.c[1].k == 'num' else '[]'
            if s.ty(n.c[0])[-1:] == '*': return 'M', s.S(n.c[0]), ('*', i)
            b = s.loc(n.c[0]); return b and (b[0], b[1], b[2] + (i,))
        if k == 'un' and n.op == '*': return 'M', s.S(n.c[0]), ('*',)
        if k == 'call' and n.c[0].k == 'field' and n.c[0].op == 'dp': return s.recv(n.c[0])
        if k == 'call' and n.c[0].op in s.know['get'] and len(n.c) == 1: return 'M', s.S(n), tuple(s.know['get'][n.c[0].op].split('.'))
    def recv(s, f): return s.loc(f.c[0]) if f.x == '.' else ('M', s.S(f.c[0]), ('*',))
    def inner(s, n):
        k = n.k
        if k == 'id': return NOTHING
        if k in ('paren', 'cast'): return s.inner(n.c[0])
        if k == 'field': return s.eff(n.c[0]) if n.x == '->' else s.inner(n.c[0])
        if k == 'index': return join(s.eff(n.c[1]), s.eff(n.c[0]) if s.ty(n.c[0])[-1:] in ('*', '') else s.inner(n.c[0]))
        return s.eff(n.c[0]) if k == 'un' else s.eff(n)
    def eff(s, n):
        """(reads, writes, unknown call, jump)"""
        if id(n) in s.memo: return s.memo[id(n)]
        k = n.k; one = lambda l: frozenset([l]) if l else frozenset()
        if k == 'assign' or k == 'post' or k == 'un' and n.op in ('++', '--'):
            l = s.loc(n.c[0]); e = join(s.inner(n.c[0]), (one(l) if n.op != '=' else frozenset(), one(l or ('M', '', ('*',))), False, False), *[s.eff(c) for c in n.c[1:]])
        elif k == 'un' and n.op == '&': e = s.inner(n.c[0])
        elif k in ('id', 'field', 'index') or k == 'un' and n.op == '*': e = join(s.inner(n), (one(s.loc(n)), frozenset(), False, False)) if not (k == 'id' and (n.op in ('true', 'false', 'NULL', 'this') or n.op.isupper())) else NOTHING
        elif k == 'item': e = join((frozenset(), one(('L', s.bind[id(n)].no, ())), False, False), *[s.eff(c) for c in n.c])
        elif k == 'call': e = s.called(n, one)
        else: e = join(*[s.eff(c) for c in n.c], (frozenset(), frozenset(), k in ('new', 'raw') or k == 'un' and n.op == 'delete', k in JUMP))
        s.memo[id(n)] = e; return e
    def called(s, n, one):
        f, args = n.c[0], n.c[1:]; e = join(*[s.eff(a) for a in args]); nm = f.op if f.k in ('id', 'field') else ''; vec = f.k == 'field' and s.ty(f.c[0]).rstrip(' *') in VEC; wild = ('M', '', ('*',))
        target = lambda a: s.loc(a.c[0]) if a.k == 'un' and a.op == '&' else s.loc(a) if a.k == 'call' else wild
        if f.k == 'id' and id(f) not in s.bind:
            if nm.startswith('V3_'): return join(e, (frozenset(), one(target(args[0]) if args else wild), False, False))
            if nm in PURE or nm.startswith('V_') and nm.isupper() or nm in s.know['types'] and nm not in s.know['call']: return e
            if nm in READS: return join(e, (one(wild), frozenset(), False, False))
            if nm in OUT: return join(e, (frozenset(), frozenset(target(a) or wild for a in args[:1] + [a for a in args[1:] if a.k == 'un' and a.op == '&']), False, False))
        if f.k == 'field':
            if nm in s.know['get'] and not args: return join(s.inner(f.c[0]) if f.x == '.' else s.eff(f.c[0]), (one(s.loc(n)), frozenset(), False, False))
            if vec and nm in PUREM: return join(e, s.eff(f.c[0]), (one(s.recv(f)), frozenset(), False, False))
            if vec and nm in MUT: return join(e, s.inner(f.c[0]) if f.x == '.' else s.eff(f.c[0]), (one(s.recv(f)), one(s.recv(f)), False, False))
            e = join(e, s.eff(f.c[0]))
        w = set()
        for a in [*args, *([f.c[0]] if f.k == 'field' and f.x == '.' else [])]:
            a = a.c[0] if a.k == 'un' and a.op == '&' else a; t = s.ty(a); l = s.loc(a) if a.k in ('id', 'field', 'index') and (t not in NUMERIC and t[-1:] != '*' or a.up is not None and a.up.k == 'un') else None
            if l and l[0] == 'L': w.add(l); s.exposed.add(l[1])
        return join(e, (frozenset(), frozenset(w), True, False))
    def free(s, a, b):
        """may two effects change places?"""
        if a[3] or b[3] or a[2] and b[2]: return False
        for x, y in ((a, b), (b, a)):
            if any(clash(p, q, s.exposed) for p in x[1] for q in y[0]) or x[2] and any(p[0] == 'M' or p[1] in s.exposed for p in y[0] | y[1]): return False
        return not any(clash(p, q, s.exposed) for p in a[1] for q in b[1])
    def pure(s, n): e = s.eff(n); return not e[1] and not e[2] and not e[3]
    def spec(s, n): return s.pure(n) and all(r[0] == 'L' or r[1] in ('', 'this') for r in s.eff(n)[0])   # may be evaluated although the test failed: no pointer is followed



def join(*es):
    return frozenset().union(*[e[0] for e in es]), frozenset().union(*[e[1] for e in es]), any(e[2] for e in es), any(e[3] for e in es)


def clean(t):
    t = re.sub(r'\b(class|struct|enum|union|static|register|extern|volatile)\s+', '', norm(t)); t = re.sub(r'^const (?!.*\*)', '', t); return re.sub(r'\s*\bconst\b$', '', t).strip()


class Edits(Body):
    """every edit is (kind, ((start, end, new text), ...))"""
    def all(s):
        out = {}
        for f in (s.moves, s.decls, s.temps, s.inlines, s.types_, s.exprs, s.branches, s.returns, s.loops, s.assigns, s.vectors, s.switches, s.locals2, s.orders, s.bytes):
            try:
                for kind, parts in f():
                    parts = tuple(sorted(parts)); new = put(s.t, parts)
                    if new != s.t and new not in out and parts[0][0] > s.brace and all(p[1] <= q[0] for p, q in zip(parts, parts[1:])): out[new] = kind, parts
            except (IndexError, KeyError, AttributeError, TypeError) as e:
                if os.environ.get('SEARCH_DEBUG'): raise
        return out

    # helpers for text
    def blocks(s): return [n for n in s.tree.walk() if n.k == 'block']
    def stmts(s, n): return n.c if n.k == 'block' else [n]
    def wrap(s, n, i, extra='', drop=0):
        """n as a block at indentation i; extra: further statements; drop: that many statements less at the end"""
        c = s.stmts(n)
        if drop: c = c[:-drop]
        x = ''.join(f'{i}\t{s.re(q, i)}\n' for q in c); return '{\n' + x + (f'{i}\t{extra}\n' if extra else '') + i + '}'
    def re(s, q, i, deep=1):
        """statement text for indentation i + deep"""
        return s.T(q).replace('\n' + s.ind(q), '\n' + i + '\t' * deep)
    def flat(s, n, i, drop=0):
        """statements of n one after another at indentation i"""
        c = s.stmts(n); c = c[:-drop] if drop else c; return ('\n' + i).join(s.re(q, i, 0) for q in c)
    def ends(s, n):
        c = s.stmts(n); return bool(c) and c[-1].k in ('return', 'break', 'continue', 'goto')
    def hasdecl(s, n): return any(q.k == 'decl' for q in s.stmts(n))
    def notof(s, n):
        while n.k == 'paren': n = n.c[0]
        if n.k == 'bin' and n.op in NEG: return f'{s.T(n.c[0])} {NEG[n.op]} {s.T(n.c[1])}'
        if n.k == 'un' and n.op == '!': return s.T(n.c[0].c[0] if n.c[0].k == 'paren' else n.c[0])
        if n.k == 'bin' and n.op in ('&&', '||'):
            o = {'&&': '||', '||': '&&'}[n.op]; f = lambda q: f'({s.notof(q)})' if q.k == 'bin' and q.op == '||' and o == '&&' or q.k == 'paren' and o == '&&' else s.notof(q); return f'{f(n.c[0])} {o} {f(n.c[1])}'
        return '!' + s.W(n, 13)
    def new(s, base):
        base = re.sub(r'\W', '', base) or 'value'; n = base; i = 2
        while n in s.names or n in BASIC or n in s.know['types']: n = f'{base}{i}'; i += 1
        return n
    def called_(s, n):
        """a name for the value of n"""
        while n.k in ('paren', 'cast', 'un') and n.c: n = n.c[0]
        if n.k == 'call': return re.sub(r'^get_', '', (n.c[0].op if n.c[0].k in ('id', 'field') else 'value').split('::')[-1])
        if n.k in ('field', 'id'): return n.op.split('::')[-1]
        if n.k == 'index': return s.called_(n.c[0])
        return {'float': 'f', 'double': 'd', 'int': 'n', 'bool': 'on'}.get(s.ty(n), 'value')

    # ---- order of statements
    def moves(s):
        for b in s.blocks():
            c = b.c; E = [s.eff(q) for q in c]
            for i in range(len(c)):
                for way in (1, -1):
                    j = i + way; n = 0
                    while 0 <= j < len(c) and n < 8 and s.free(E[i], E[j]):
                        n += 1; lo, hi = min(i, j), max(i, j); order = [*range(lo, hi + 1)]; order.remove(i); order.insert(0 if way < 0 else len(order), i)
                        if way > 0 or n > 1: yield 'move', self_order(s, c, lo, hi, order)
                        j += way
            for i in range(len(c) - 1):                               # a pair of statements moves together
                for way in (1, -1):
                    j = i + 2 if way > 0 else i - 1; n = 0; two = join(E[i], E[i + 1])
                    while 0 <= j < len(c) and n < 4 and s.free(two, E[j]):
                        n += 1; lo, hi = min(i, j), max(i + 1, j); order = [q for q in range(lo, hi + 1) if q not in (i, i + 1)]; order = [i, i + 1] + order if way < 0 else order + [i, i + 1]
                        if n > 1 or way > 0: yield 'move2', self_order(s, c, lo, hi, order)
                        j += way

    def orders(s):
        for b in s.blocks():
            c = b.c; E = [s.eff(q) for q in c]
            for n in (3, 4, 5):
                for i in range(len(c) - n + 1):
                    if all(c[q].k == 'expr' for q in range(i, i + n)) and all(s.free(E[p], E[q]) for p, q in itertools.combinations(range(i, i + n), 2)):
                        for w in itertools.permutations(range(i, i + n)):
                            if w[0] != i and w[-1] != i + n - 1: yield 'orders', self_order(s, c, i, i + n - 1, list(w))

    def bytes(s):
        """x = LITTLE_LONG(x); on members just read from a file: no code on this machine, but it counts for the order of operands"""
        W = {'int': 'LONG', 'unsigned int': 'LONG', 'long': 'LONG', 'unsigned long': 'LONG', 'short': 'SHORT', 'unsigned short': 'SHORT', 'float': 'FLOAT'}; have = s.know['little']
        if not have: return
        for b in s.blocks():
            for k, st in enumerate(b.c):
                heads = [st] if st.k in ('expr', 'decl', 'return') else st.c[:1] if st.k in ('if', 'while') else st.c[:2] if st.k == 'for' else []; ef = [s.eff(h) for h in heads]; base = {}
                for h in heads:
                    for n in h.walk():
                        if n.k != 'field' or W.get(s.ty(n)) not in have or not s.pure(n) or '(' in s.T(n) or not ('->' in s.T(n) or '[' in s.T(n)): continue
                        u, q = n.up, n; ok = not (u is not None and (u.k == 'un' and u.op in ('&', '++', '--') or u.k == 'post' or u.k == 'assign' and u.c[0] is n))
                        while ok and u is not None and q is not h: ok = not (u.k == 'bin' and u.op in ('&&', '||') and u.c[0] is not q or u.k == 'cond' and u.c[0] is not q); q, u = u, u.up
                        if ok and not any(clash(w, x, s.exposed) for e in ef for w in e[1] for x in s.eff(n)[0]) and not any(id(z) in s.bind and st.a <= s.bind[id(z)].decl.a < st.b for z in n.walk() if s.bind.get(id(z)) and s.bind[id(z)].decl is not None): base.setdefault(s.S(n.c[0]), []).append(n)
                row = lambda x, ty: f'{x} = LITTLE_{W[ty]}({x});'; i = s.ind(st)
                for v, ns in base.items():
                    own = {s.T(n): s.ty(n) for n in ns}; own = {x: y for x, y in own.items() if row(x, y) not in s.t}
                    for x, y in own.items(): yield 'bytes', [(st.a, st.a, f'{row(x, y)}\n{i}')]
                    if any(clash(w, x, s.exposed) for z in b.c[k:] for w in s.eff(z)[1] for x in s.eff(ns[0].c[0])[0]): continue
                    every = {}
                    for z in b.c[k:]:
                        for n in z.walk():
                            if n.k == 'field' and s.S(n.c[0]) == v and W.get(s.ty(n)) in have and row(s.T(n), s.ty(n)) not in s.t: every.setdefault(s.T(n), s.ty(n))
                    for g in (own, every):
                        if len(g) > 1: yield 'bytes', [(st.a, st.a, ''.join(f'{row(x, y)}\n{i}' for x, y in g.items()))]

    # ---- declarations
    def drop(s, v):
        """parts that take the declaration of v out"""
        d = v.decl; c = d.c
        if len(c) == 1:
            a = s.t.rfind('\n', 0, d.a); b = d.b; e = s.t.find('\n', b); return [(a, e if not s.t[b:e].strip() else b, '')] if not s.t[a:d.a].strip() else [(d.a, d.b, '')]
        i = c.index(v.item); return [(c[i].a, c[i + 1].a, '')] if i == 0 else [(c[i - 1].b, c[i].b, '')]
    def dtext(s, v, init=''):
        st = v.ptr; return f'{norm(v.decl.op)} {st}{v.name}{v.arr}{init};'
    def top(s, b):
        """position and indentation for a declaration at the start of a block"""
        i = s.ind(b.c[0]) if b.c else s.ind(b) + '\t'; return b.a + 1, i
    def stmt(s, n):
        """the statement of a block that contains n, with its block"""
        while n.up is not None and not (n.up.k == 'block'): n = n.up
        return n, n.up
    def deep(s, v):
        """innermost block that holds every use"""
        if not v.uses: return None
        chains = []
        for u in v.uses:
            q, c = u, []
            while q is not None:
                if q.k == 'block' and not (q.up is not None and q.up.k == 'switch'): c.append(q)
                q = q.up
            chains.append(c[::-1])
        b = None
        for t in zip(*chains):
            if any(x is not t[0] for x in t): break
            b = t[0]
        return b
    def looped(s, b, v):
        """does a loop lie between the home of v and block b?"""
        while b is not None and b is not v.home:
            if b.k in ('for', 'while', 'do'): return True
            b = b.up
        return False
    def decls(s):
        for v in s.vars:
            if v.decl is None or not v.uses: continue
            d, it = v.decl, v.item; const = re.search(r'\b(const|static)\b', d.op) and '*' not in v.ptr or '&' in v.ptr or re.search(r'\bstatic\b', d.op); infor = d.up is not None and d.up.k == 'for'; i = s.ind(d); one = sum(w.name == v.name for w in s.vars) == 1
            if it.c and it.c[0].k != 'init' and not v.arr and not const:
                e = ', '.join(s.T(q) for q in it.c)
                value = e if it.x[2] == '=' or len(it.c) == 1 else None; vec = v.ty in VEC and not v.ptr
                if value is not None and not infor:
                    if len(d.c) == 1:
                        yield 'split', [(d.a, d.b, f'{s.dtext(v)}\n{i}{v.name} = {value};')]
                        if one and d.up is not s.tree: p, j = s.top(s.tree); yield 'split', [(p, p, f'\n{j}{s.dtext(v)}'), (d.a, d.b, f'{v.name} = {value};')]
                        elif d.up.c[0] is not d: p, j = s.top(d.up); yield 'split', [(p, p, f'\n{j}{s.dtext(v)}'), (d.a, d.b, f'{v.name} = {value};')]
                        if vec and it.x[2] == '=': yield 'ctor', [(d.a, d.b, f'{norm(d.op)} {v.name}({value});')]
                        if vec and it.x[2] == '(': yield 'ctor', [(d.a, d.b, f'{norm(d.op)} {v.name} = {value};')]
                    elif it is d.c[-1]: yield 'split', [(it.a + len(v.ptr) + len(v.name), it.b, ''), (d.b, d.b, f'\n{i}{v.name} = {value};')]
                if infor:
                    q = d.up; f, bb = s.stmt(q)
                    if len(d.c) == 1 and f is q: yield 'split', [(f.a, f.a, f'{s.dtext(v)}\n{s.ind(f)}'), (d.a, d.b, f'{v.name} = {value}')]
                if value is None and vec and len(d.c) == 1:
                    yield 'ctor', [(d.a, d.b, f'{v.ty} {v.name};\n{i}{v.name}.set({e});')]; yield 'ctor', [(d.a, d.b, f'{v.ty} {v.name} = {v.ty}({e});')]; yield 'ctor', [(d.a, d.b, f'{v.ty} {v.name};\n{i}{v.name} = {v.ty}({e});')]
                    if len(it.c) == 3: yield 'ctor', [(d.a, d.b, f'{v.ty} {v.name};' + ''.join(f'\n{i}{v.name}[{k}] = {s.T(q)};' for k, q in enumerate(it.c)))]
            if infor or const: continue
            u = min(v.uses, key=lambda q: q.a)
            if not it.c:
                f, b = s.stmt(u)
                q = f.c[0] if f.k == 'expr' and b is not None else None; good = b is not None and all(b.a <= w.a < b.b for w in v.uses) and not (b.up is not None and b.up.k == 'switch')
                if good and q is not None and q.k == 'assign' and q.op == '=' and q.c[0] is u and not v.arr and not any(w is not u and q.a <= w.a < q.b for w in v.uses) and not (s.looped(b, v) and not s.fresh(v, f)):
                    yield 'join', [*s.drop(v), (f.a, f.b, s.dtext(v, f' = {s.T(q.c[1])}'))]
                if good and q is not None and q.k == 'call' and v.ty in VEC and q.c[0].k == 'field' and q.c[0].op == 'set' and q.c[0].c[0] is u and len(q.c) == 4: yield 'join', [*s.drop(v), (f.a, f.b, f'{v.ty} {v.name}({", ".join(s.T(z) for z in q.c[1:])});')]
                if b is not None and f.k == 'for' and u.up.k == 'assign' and u.up.up is f and f.c[0] is u.up and good and u.up.c[0] is u: yield 'join', [*s.drop(v), (u.a, u.a, f'{norm(d.op)} {v.ptr}')]
                h = s.deep(v)
                if h is not None:
                    f = next((q for q in h.c if q.a <= u.a < q.b), None)
                    if f is not None and not (f.k == 'decl' and f is d):
                        z = h.c.index(f) if f in h.c else 0
                        if not (h is d.up and (z and h.c[z - 1] is d)) and not (h is not d.up and s.looped(h, v) and not s.fresh(v, f)): yield 'sink', [*s.drop(v), (f.a, f.a, f'{s.dtext(v)}\n{s.ind(f)}')]
                        if h is not d.up and h.c and f is not h.c[0] and not s.looped(h, v): p, j = s.top(h); yield 'sink', [*s.drop(v), (p, p, f'\n{j}{s.dtext(v)}')]
                if one and d.up is not s.tree: p, j = s.top(s.tree); yield 'hoist', [*s.drop(v), (p, p, f'\n{j}{s.dtext(v)}')]
                elif d.up is not None and d.up.k == 'block' and d.up.c[0] is not d: p, j = s.top(d.up); yield 'hoist', [*s.drop(v), (p, p, f'\n{j}{s.dtext(v)}')]
    def fresh(s, v, f):
        """is the first thing that happens to v in statement f a complete store?"""
        u = min(v.uses, key=lambda q: q.a); p = u.up
        return p is not None and p.k == 'assign' and p.op == '=' and p.c[0] is u and (p.up is f or p.up is not None and p.up.k == 'for')

    # ---- a local for an expression and back
    def heads(s, n):
        """(expressions that a statement evaluates once, before anything else of it)"""
        if n.k in ('expr', 'return', 'if', 'switch'): return [q for q in n.c[:1]]
        if n.k == 'decl': return [q for it in n.c for q in it.c if q.k != 'init'][:1 if len(n.c) > 1 else 9]
        if n.k == 'for': return [q for q in n.c[:1] if q.k not in ('decl', 'none')] + ([n.c[0].c[0].c[0]] if n.c[0].k == 'decl' and len(n.c[0].c) == 1 and n.c[0].c[0].c else [])
        return []
    def certain(s, e, h):
        """is e always evaluated when h is?"""
        q = e
        while q is not h:
            p = q.up
            if p is None: return False
            if p.k == 'bin' and p.op in ('&&', '||') and q is p.c[1] or p.k == 'cond' and q is not p.c[0]: return False
            q = p
        return True
    def value(s, e):
        p = e.up
        if p is None: return False
        if p.k in ('assign',) and p.c[0] is e or p.k == 'post' or p.k == 'un' and p.op in ('&', '++', '--', 'delete') or p.k == 'call' and p.c[0] is e or p.k == 'field' and p.x == '.' or p.k == 'cast' and p.op[-1] == '&': return False
        return not (p.k == 'index' and p.c[0] is e and s.ty(e)[-1:] != '*')
    def outer(s, q):
        while q.up is not None and q.up.k == 'paren': q = q.up
        return q
    def object(s, e): return e.k in ('id', 'field', 'index') or e.k == 'un' and e.op == '*' or e.k == 'paren' and s.object(e.c[0])
    def temps(s):
        cand = {}
        for b in s.blocks():
            for k, st in enumerate(b.c):
                if st.k == 'label' or st.k == 'decl' and b.up is not None and b.up.k == 'switch': continue
                hs = s.heads(st); inside = {}
                scan = [(h, e) for h in hs for e in h.walk()] + ([(st, e) for c in st.c for e in c.walk()] if st.k in ('for', 'while', 'do', 'if') else [])
                for h, e in scan:
                    if e.k not in ('bin', 'field', 'index', 'call', 'un', 'cond', 'cast', 'id', 'paren') or e.k == 'id' and id(e) in s.bind or e.k == 'bin' and e.op == ',': continue
                    x = s.S(e)
                    if len(x) < 3 and e.k != 'id' or len(x) > 160 or '//' in x or x in inside: continue
                    t = s.ty(e)
                    if not t or t in ('void',) or '[' in t or '(' in t: continue
                    ef = s.eff(e); whole = h is not st
                    if ef[1] or ef[3] or ef[2] and (not whole or not s.certain(e, h)): continue
                    if e.k == 'id' and (x in ('this', 'true', 'false', 'NULL') or x.isupper()): continue
                    inside[x] = e; same = [q for q in st.walk() if q.k == e.k and s.S(q) == x]; near = same
                    if ef[2]:
                        q = e; bad = False                            # a call: nothing else of the statement may come before it
                        while q is not h:
                            for z in q.up.c:
                                if z is not q and (s.eff(z)[2] or s.eff(z)[1] or not s.free(ef, s.eff(z))): bad = True
                            q = q.up
                        if bad or not whole: continue
                        near = [e]
                    elif not (whole and s.certain(e, h)) and any(r[0] == 'M' and r[1] and r[1] != 'this' for r in ef[0]) and not any(s.certain(q, z) for z in hs for q in near): continue   # behind a test: the pointer may be null
                    if not ef[2]:                                         # the whole statement must not change it
                        w = s.eff(st)
                        clean_ = lambda w: not any(clash(p, q, s.exposed) for p in w[1] for q in ef[0]) and not (w[2] and any(p[0] == 'M' or p[1] in s.exposed for p in ef[0]))
                        if not clean_(w):
                            if st.k == 'expr' and st.c[0].k == 'assign' and not w[2] or st.k == 'decl': near = [q for q in near if any(q is z for z in (st.c[0].c[1] if st.k == 'expr' else st).walk())]
                            elif whole and s.certain(e, h) and clean_(s.eff(h)) and st.k in ('if', 'switch'): near = [q for q in h.walk() if q.k == e.k and s.S(q) == x]
                            else: continue
                        far = list(near)
                        if clean_(w) or st.k == 'expr' and s.loc(st.c[0].c[0]) and not any(clash(p, q, s.exposed) for p in s.eff(st)[1] for q in ef[0]):
                            for z in b.c[k + 1:k + 40]:
                                if not clean_(s.eff(z)): break
                                far += [q for q in z.walk() if q.k == e.k and s.S(q) == x]
                    else: far = near
                    yield from s.temp(st, e, t, near, far, b)
    def temp(s, st, e, t, near, far, b):
        i = s.ind(st); n = s.new(s.called_(e)); x = s.T(e.c[0]) if e.k == 'paren' else s.T(e); vec = t in VEC; ptr = t[-1:] == '*'; plain = t in NUMERIC or ptr or not vec and not any(q.up is not None and q.up.k == 'field' and q.up.x == '.' for q in far) and not re.match(r'\w+_[te]$', t)
        near, far = ([s.outer(q) for q in z] for z in (near, far))
        for use in ([near] if len(far) == len(near) else [near, far]):
            val = [q for q in use if s.value(q)]
            if plain:
                if not val or e.k == 'id' and len(val) < 2: continue
                for ty in ([t] if t != 'double' else ['float', 'double']):
                    yield ('clock' if s.S(e) in s.know['far'] else 'temp' if len(val) > 1 else 'temp1'), [(st.a, st.a, f'{ty}{"" if ptr else " "}{n} = {x};\n{i}')] + [(q.a, q.b, n) for q in val]
            else:
                obj = s.object(e); every = [q for q in use if not (q.up.k == 'cast')]
                if not every: continue
                rep = [(q.a, q.b, n) for q in every]
                if vec and all(q.up.k not in ('un', 'assign') or q.up.k == 'assign' and q is not q.up.c[0] for q in every):
                    yield 'temp1', [(st.a, st.a, f'{t} {n} = {x};\n{i}')] + rep; yield 'temp1', [(st.a, st.a, f'{t} {n};\n{i}{n} = {x};\n{i}')] + rep
                    if obj and e.k != 'id': yield 'ref', [(st.a, st.a, f'const {t} &{n} = {x};\n{i}')] + rep
                if not obj or s.eff(e)[0] and e.k == 'id' and all(q[0] == 'L' for q in s.eff(e)[0]): continue   # no second name for a local
                if len(every) > 1:
                    yield 'ref', [(st.a, st.a, f'{t} &{n} = {x};\n{i}')] + rep
                    yield 'ref', [(st.a, st.a, f'{t} *{n} = &{s.W(e, 13)};\n{i}')] + [((q.a, q.up.b, f'{n}->{q.up.op}') if q.up.k == 'field' and q.up.x == '.' and q.up.c[0] is q else (q.up.a, q.up.b, n) if q.up.k == 'un' and q.up.op == '&' else (q.a, q.b, f'(*{n})')) for q in every]
    def inlines(s):
        for v in s.vars:
            if v.item is None or v.arr or not v.uses or v.decl.up is None: continue
            it, d = v.item, v.decl; sets = [q for q in v.uses if q.up.k == 'assign' and q.up.c[0] is q or q.up.k in ('post',) or q.up.k == 'un' and q.up.op in ('++', '--', '&')]
            if it.c and not sets and it.c[0].k != 'init' and len(it.c) == 1: e, at, b, uses = it.c[0], d, d.up, v.uses; gone = s.drop(v)
            elif not it.c and len(sets) == 1 and sets[0].up.k == 'assign' and sets[0].up.op == '=' and sets[0].up.up.k == 'expr' and sets[0].up.up.up.k == 'block':
                e = sets[0].up.c[1]; at = sets[0].up.up; b = at.up; uses = [q for q in v.uses if q is not sets[0]]; j = s.t.rfind('\n', 0, at.a); gone = s.drop(v) + [(j if not s.t[j:at.a].strip() else at.a, at.b, '')]
            else: continue
            if b.k != 'block' or not uses or any(u.a < at.b or u.a > b.b for u in uses) or len(uses) > 12: continue
            ef = s.eff(e); last = max(u.a for u in uses); te, tv = s.ty(e), v.ty + ' *' * v.ptr.count('*')
            ref = '&' in v.ptr; vec = v.ty in VEC and not v.ptr
            if ef[1] or ef[3] or ef[2] and len(uses) > 1 or len(uses) > 1 and e.b - e.a > 40: continue
            if vec and any(q.up.k == 'field' and q.up.op in MUT or q.up.k == 'index' and q.up.up.k in ('assign', 'post') and q.up.up.c[0] is q.up for q in v.uses): continue
            rest = [q for q in b.c if q.a >= at.b and q.a <= last]
            if ef[2]:
                f = next(q for q in rest if q.a <= uses[0].a < q.b)
                if f is not rest[0] or not any(uses[0] is z for h in s.heads(f) for z in h.walk() if s.certain(z, h)) or any(s.eff(z)[2] for h in s.heads(f) for z in h.walk() if z.k == 'call' and not (z.a <= uses[0].a < z.b)): continue
            elif not ref:
                w = join(*[s.eff(q) for q in rest]); tail = rest[-1]
                if tail.k in ('expr', 'return', 'decl') and last == max(u.a for u in uses):
                    w = join(*[s.eff(q) for q in rest[:-1]], NOTHING, *[(frozenset(), s.eff(z)[1], False, False) for z in tail.walk() if z.k in ('post',) or z.k == 'un' and z.op in ('++', '--')])
                    if len(rest) and s.eff(tail)[2] and any(p[0] == 'M' or p[1] in s.exposed for p in ef[0]) and sum(z.k == 'call' and s.eff(z)[2] for z in tail.walk()) > 1: continue
                if any(clash(p, q, s.exposed) for p in w[1] for q in ef[0]) or w[2] and any(p[0] == 'M' or p[1] in s.exposed for p in ef[0]): continue
            if not ref and not vec and te and te.replace(' ', '') != tv.replace(' ', '') and {te, tv} != {'float', 'double'}:
                if te in NUMERIC and tv in NUMERIC: x = f'({tv}){s.W(e, 13)}'; y = x
                else: continue
            else: x = s.T(e); y = None
            z = s.t[e.a:e.b]; pr = 14 if y is None else 13
            rep = []
            for u in uses:
                p = u.up; need = 14 if p.k in ('field', 'index', 'post', 'call') and p.c[0] is u else 13 if p.k in ('un', 'cast') else PREC.get(p.op, 0) + (p.c[-1] is u) if p.k == 'bin' else 3 if p.k == 'cond' and p.c[0] is u else 1
                if y is not None: rep.append((u.a, u.b, y if need <= 13 else f'({y})')); continue
                if '*' in v.ptr and p.k == 'field' and e.k == 'un' and e.op == '&': rep.append((p.a, p.b, f'{s.W(e.c[0], 14)}.{p.op}'))
                else: rep.append((u.a, u.b, s.W(e, need)))
            if '*' in v.ptr and e.k == 'cast' and len(uses) > 1: continue
            yield ('inline' if len(uses) > 1 else 'inline1'), gone + rep

    # ---- types of locals
    def types_(s):
        for v in s.vars:
            if v.item is None or v.ptr or v.arr or len(v.decl.c) > 9: continue
            sign = any(q.up.k == 'post' and q.up.op == '--' or q.up.k == 'un' and q.up.op in ('--', '-') or q.up.k == 'assign' and q.up.op == '-=' or q.up.k == 'bin' and (q.up.op == '-' or any(z.k == 'un' and z.op == '-' for z in q.up.c) or q.up.op in ('>=', '<') and s.S(q.up.c[1]) == '0') for q in v.uses)
            t = v.ty; logic = all(q.up.k in ('if', 'cond', 'return') or q.up.k == 'un' and q.up.op == '!' or q.up.k == 'bin' and q.up.op in ('&&', '||', '==', '!=') or q.up.k == 'assign' and (q.up.c[0] is not q or s.S(q.up.c[1]) in ('0', '1', 'true', 'false') or s.ty(q.up.c[1]) == 'bool') for q in v.uses)
            to = {'float': ['double'], 'double': ['float'], 'int': ['unsigned int'] * (not sign) + ['long'] * 0 + ['bool'] * logic + ['short'] * 0, 'unsigned int': ['int'], 'unsigned long': ['unsigned int', 'int'], 'long': ['int'], 'bool': ['int', 'unsigned char'], 'unsigned char': ['int', 'char', 'bool'] if logic else ['int', 'char'], 'char': ['int', 'unsigned char'], 'short': ['int', 'unsigned short'], 'unsigned short': ['int', 'short']}.get(t, [])
            if any(q.up.k == 'un' and q.up.op == '&' for q in v.uses): continue
            for n in to:
                pre = 'const ' if re.search(r'\bconst\b', v.decl.op) else ''
                if len(v.decl.c) == 1: a = v.decl.a; yield 'type', [(a, a + len(v.decl.op), pre + n)]
                else: yield 'type', [*s.drop(v), (v.decl.a, v.decl.a, f'{pre}{n} {s.T(v.item)};\n{s.ind(v.decl)}')]

    # ---- expressions
    def chain(s, n, ops):
        """[(operator, term)] of a + b - c"""
        return [*s.chain(n.c[0], ops), (n.op, n.c[1])] if n.k == 'bin' and n.op in ops else [(ops[0], n)]
    def exprs(s):
        for n in s.tree.walk():
            k, op, up = n.k, n.op, n.up
            if k in ('bin', 'cond', 'un', 'call', 'cast', 'index', 'field', 'num', 'paren', 'id') and '//' in s.t[n.a:n.b]: continue
            if k == 'bin':
                a, b = n.c; p = PREC.get(op, 0); num = a.k == 'num' or b.k == 'num'; calls = s.eff(a)[2] or s.eff(b)[2]; still = not s.eff(a)[1] and not s.eff(b)[1] and not (s.eff(a)[2] and s.eff(b)[2]); fl = s.ty(n) in ('float', 'double') or s.ty(n) in VEC or not s.ty(n)
                if op in ('*', '+', '&', '|', '^') and still and not (op == '+' and (s.ty(a)[-1:] == '*' or s.ty(b)[-1:] == '*')) and not (op == '*' and s.ty(a) in VEC) and not (op in '&|^' and (num or s.S(b).isupper())): yield 'swap', [(n.a, n.b, f'{s.W(b, p)} {op} {s.W(a, p + 1)}')]
                if op in FLIP and still and (not num or op not in ('==', '!=')) and a.k not in ('num', 'str') and not (b.k == 'id' and s.S(b).isupper()) and not (b.k in ('num', 'str') or s.S(b) in ('0', 'NULL', 'true', 'false')): yield 'mirror', [(n.a, n.b, f'{s.W(b, p + (p == 8 and 0))} {FLIP[op]} {s.W(a, p + 1)}')]
                if op in ('+', '-', '*', '&&', '||', '|') and not (up is not None and up.k == 'bin' and up.op in ({'+': '+-', '-': '+-', '*': '*'}.get(op, op)) and up.c[0] is n):
                    ops = ('+', '-') if op in '+-' else (op,); c = s.chain(n, ops)
                    if len(c) > 2 and op in ('+', '-', '*') and still and not any(s.eff(x)[2] for _, x in c) and not any(s.ty(x)[-1:] == '*' for _, x in c): yield from s.regroup(n, c, ops[0], p, fl)
                    if op in ('&&', '||') and len(c) <= 5:
                        for i in range(len(c) - 1):
                            x, y = c[i][1], c[i + 1][1]; ex, ey = s.eff(x), s.eff(y)
                            safe = lambda e: not e[1] and not e[2] and all(r[0] == 'L' or r[1] in ('', 'this') for r in e[0])
                            if safe(ex) and not ey[1] and not ey[2] and (safe(ey) or not ({r[1] for r in ey[0]} & {s.S(z) for z in x.walk()} | {r for r in ey[0] if r[0] == 'L'} & ex[0])): yield 'swap', [(x.a, y.b, f'{s.T(y)}{s.t[x.b:y.a]}{s.T(x)}')]
                if op in ('<', '>', '<=', '>=') and s.ty(a) in ('int', 'unsigned int', 'short', 'long', 'char') and re.fullmatch(r'\d+', s.S(b)) or op in ('<', '>', '<=', '>=') and s.ty(a) == s.ty(b) == 'int' and b.k == 'bin' and b.op == '-' and s.S(b.c[1]) == '1':
                    o, d = {'>': ('>=', 1), '<': ('<=', -1), '>=': ('>', -1), '<=': ('<', 1)}[op]
                    if b.k == 'num': v = int(b.op) + d; v >= 0 and (yield 'bound', [(n.a, n.b, f'{s.T(a)} {o} {v}')])
                    elif d == 1: yield 'bound', [(n.a, n.b, f'{s.T(a)} {o} {s.T(b.c[0])}')]
                if op in ('*', '/') and b.k == 'num' and s.ty(b) in ('float', 'double') and s.ty(a) in ('float', 'double', 'vec3_t', 'int'):
                    x = float(b.op.rstrip('fF')); r = 1 / x if x else 0; q = repr(round(r, 6)); f = 'f' * (b.op[-1] in 'fF')
                    if r and abs(float(q) - r) < 1e-12 and len(q) < 8 and (op == '/' or r > 1 and r == int(r)): yield 'recip', [(n.a, n.b, f'{s.W(a, p)} {"/" if op == "*" else "*"} {q}{f}')]
                    if op == '*' and x == 2 and a.k in ('id', 'field', 'index'): yield 'recip', [(n.a, n.b, f'({s.T(a)} + {s.T(a)})')]
                if op == '*' and s.S(b) in ('-1.0f', '-1', '-1.0'): yield 'neg', [(n.a, n.b, f'-{s.W(a, 13)}')]
                if op == '*' and a.k == 'un' and a.op == '-' and a.c[0].k != 'num': yield 'neg', [(n.a, n.b, f'-({s.T(a.c[0])} * {s.T(b)})')]
                if op == '+' and s.S(a) == s.S(b) and s.ty(a) == 'float': yield 'recip', [(n.a, n.b, f'{s.T(a)} * 2.0f')]
                if op in ('+', '-') and fl:                                # a * c + b * c
                    if a.k == b.k == 'bin' and a.op == b.op == '*':
                        for i in (0, 1):
                            for j in (0, 1):
                                if s.S(a.c[i]) == s.S(b.c[j]): yield 'factor', [(n.a, n.b, f'({s.W(a.c[1 - i], 12)} {op} {s.W(b.c[1 - j], 12)}) * {s.W(a.c[i], 13)}')]
                if op == '*':
                    for x, y in ((a, b), (b, a)):
                        if x.k == 'paren' and x.c[0].k == 'bin' and x.c[0].op in '+-' and y.k in ('id', 'num', 'field', 'index') and fl: yield 'factor', [(n.a, n.b, f'({s.W(x.c[0].c[0], 12)} * {s.T(y)} {x.c[0].op} {s.W(x.c[0].c[1], 12)} * {s.T(y)})')]
                if op == '+' and b.k == 'un' and b.op == '-': yield 'neg', [(n.a, n.b, f'{s.T(a)} - {s.W(b.c[0], 12)}')]
                if op in ('==', '!='):
                    ta = s.ty(a); z = s.S(b)
                    if z in ('0', '0.0f', 'NULL', 'false', 'true') and (up is None or up.k in ('if', 'while', 'for', 'un', 'paren', 'bin') and (up.k != 'bin' or up.op in ('&&', '||'))): yield 'test', [(n.a, n.b, ('' if (op == '!=') != (z == 'true') else '!') + s.W(a, 13 if (op == '==') != (z == 'true') else 4))]
            if k in ('id', 'field', 'index', 'call', 'un', 'paren', 'bin') and up is not None and (up.k in ('if', 'while') and up.c[0] is n or up.k == 'un' and up.op == '!' or up.k == 'bin' and up.op in ('&&', '||') or up.k == 'cond' and up.c[0] is n or up.k == 'for' and up.c[1] is n) and not (k == 'un' and op == '!') and not (k == 'bin' and (op in FLIP or op in ('&&', '||'))):
                t = s.ty(n); no = up.k == 'un'; z = {'bool': 'true', 'float': '0.0f'}.get(t, 'NULL' if t[-1:] == '*' else '0' if t in NUMERIC else ''); m = up if no else n
                if z == 'true' and k in ('id', 'field', 'call', 'index'): yield 'test', [(m.a, m.b, f'{s.W(n, 9)} == {"false" if no else "true"}')]
                elif z and k != 'paren': yield 'test', [(m.a, m.b, f'{s.W(n, 9)} {"==" if no else "!="} {z}')]
            if k == 'paren':
                c = n.c[0]; q = up
                if c.k in ('bin', 'cond') and q is not None and (q.k in ('assign', 'return', 'item', 'expr', 'if', 'call', 'paren') or q.k == 'bin' and PREC.get(q.op, 0) < PREC.get(c.op, 2) or q.k == 'bin' and q.c[0] is n and PREC.get(q.op) == PREC.get(c.op)): yield 'paren', [(n.a, n.b, s.T(c))]
            if k == 'bin' and op in ('+', '-', '*', '/') and fl_(s.ty(n)) and up is not None and (up.k in ('assign', 'return', 'item') or up.k == 'bin' and (up.c[0] is n or PREC.get(up.op, 0) < PREC[op]) and up.op in ('+', '-', '*', '/', '<', '>', '<=', '>=')): yield 'paren', [(n.a, n.b, f'({s.T(n)})')]
            if k == 'un' and op == '-' and n.c[0].k != 'num':
                t = s.ty(n.c[0]); c = n.c[0]
                if t in VEC or t == 'float': yield 'neg', [(n.a, n.b, f'{s.W(c, 12)} * -1.0f' if up is None or up.k not in ('bin',) or up.op != '/' else f'({s.W(c, 12)} * -1.0f)')]
                if up is not None and up.k == 'bin' and up.op == '*' and up.c[0] is n: yield 'neg', [(up.a, up.b, f'-({s.T(c)} * {s.T(up.c[1])})')]
                if c.k == 'paren' and c.c[0].k == 'bin' and c.c[0].op == '-': yield 'neg', [(n.a, n.b, f'({s.T(c.c[0].c[1])} - {s.T(c.c[0].c[0])})')]
                if c.k == 'paren' and c.c[0].k == 'bin' and c.c[0].op == '*': yield 'neg', [(n.a, n.b, f'-{s.W(c.c[0].c[0], 13)} * {s.T(c.c[0].c[1])}')]
            if k == 'un' and op == '!':
                c = n.c[0]
                if c.k == 'paren' and c.c[0].k == 'bin' and (c.c[0].op in ('&&', '||') or c.c[0].op in NEG): x = s.notof(c.c[0]); yield 'not', [(n.a, n.b, x if up is None or up.k in ('if', 'while', 'paren') else f'({x})')]
            if k == 'un' and op == '*' and n.c[0].k == 'id': yield 'address', [(n.a, n.b, f'{s.T(n.c[0])}[0]')]
            if k == 'un' and op == '&' and n.c[0].k == 'index' and s.ty(n.c[0].c[0])[-1:] in ('*', ']'): yield 'address', [(n.a, n.b, ('{}' if up is None or up.k in ('assign', 'item', 'call', 'return') else '({})').format(f'{s.T(n.c[0].c[0])} + {s.W(n.c[0].c[1], 12)}'))]
            if k == 'bin' and op == '+' and s.ty(a)[-1:] == '*' and s.ty(b) in ('int', 'unsigned int'): yield 'address', [(n.a, n.b, f'&{s.W(a, 14)}[{s.T(b)}]')]
            if k == 'num' and s.ty(n) in ('float', 'double') and up is not None and not (up.k == 'call' and up.c[0].op in ('set', 'vec3_t')) and up.k != 'item' and not (up.k == 'assign'): yield 'literal', [(n.a, n.b, n.op.rstrip('fF') if n.op[-1] in 'fF' else n.op + 'f')]
            if k == 'cast':
                t, c = s.ty(n), n.c[0]; f = s.ty(c)
                if '*' not in op and '&' not in op and (f in NUMERIC and t in NUMERIC): yield 'cast', [(n.a, n.b, s.W(c, 13) if up is not None and up.k in ('bin', 'un', 'cast') else s.T(c.c[0] if c.k == 'paren' else c))]
                if t == 'float' and c.k == 'paren' and c.c[0].k == 'bin': yield 'cast', [(n.a, n.b, f'(float){s.W(c.c[0].c[0], 13)} {c.c[0].op} {s.T(c.c[0].c[1])}' if s.ty(c.c[0].c[0]) in ('int', 'double', 'unsigned int') else s.T(c))]
            elif s.ty(n) == 'double' and k != 'num' and k != 'paren' and up is not None and up.k not in ('cast', 'paren') and k in ('id', 'field', 'call', 'bin', 'index') and s.value(n): yield 'cast', [(n.a, n.b, f'(float){s.W(n, 13)}')]
            elif s.ty(n) in ('int', 'unsigned int') and k in ('id', 'field', 'call', 'index') and up is not None and up.k == 'bin' and up.op in ('*', '+', '-', '/', '<', '>') and any(s.ty(q) in ('float', 'double') for q in up.c if q is not n): yield 'cast', [(n.a, n.b, f'(float){s.T(n)}')]
            if k == 'bin' and op in ('<', '>', '<=', '>=', '==', '!=') and {s.ty(a), s.ty(b)} == {'int', 'unsigned int'}:
                for q in (a, b):
                    if q.k != 'num' and q.k != 'cast': yield 'cast', [(q.a, q.b, f'({"int" if s.ty(q) != "int" else "unsigned int"}){s.W(q, 13)}')]
            if k == 'cond':
                c, x, y = n.c; c = c.c[0] if c.k == 'paren' else c; yield 'cond', [(n.a, n.b, f'{s.paren(s.notof(c))} ? {s.W(y, 3)} : {s.W(x, 3)}')]
                if c.k == 'bin' and c.op in ('<', '>', '<=', '>=') and s.ty(c.c[0]) in ('float', 'double') and {s.S(x), s.S(y)} == {s.S(c.c[0]), s.S(c.c[1])}:
                    small = (s.S(x) == s.S(c.c[0])) == (c.op[0] == '<')
                    for p_, q_ in ((c.c[0], c.c[1]), (c.c[1], c.c[0])): yield 'minmax', [(n.a, n.b, f'{"V_MIN" if small else "V_MAX"}({s.T(p_)}, {s.T(q_)})')]
                if up.k == 'call' and n in up.c[1:] and up.up.k == 'expr' and s.pure(c): i = s.ind(up); f_ = lambda q: s.t[up.a:n.a] + s.T(q) + s.t[n.b:up.b]; yield 'cond', [(up.up.a, up.up.b, f'if ({s.T(c)})\n{i}\t{f_(x)};\n{i}else\n{i}\t{f_(y)};')]
            if k == 'call' and n.c[0].k == 'id': yield from s.function(n, op, up)
            if k in ('call', 'field', 'id'): yield from s.accessor(n, up)
    def paren(s, x): return x if re.fullmatch(r'!?[\w.\->\[\]]+(\(\))?', x) else f'({x})'
    def regroup(s, n, c, plus, p, fl):
        text = lambda q, first=False: s.W(q[1], p + (0 if first else 1))
        def line(r): return ''.join((f' {o} ' if i else '') + text((o, x), not i) for i, (o, x) in enumerate(r))
        for i in range(len(c)):
            for j in range(len(c)):
                q = c[:]; q.insert(j, q.pop(i))
                if q != c and q[0][0] == plus: yield 'order', [(n.a, n.b, line(q))]
        if len(c) > 3 and c[0][0] == plus:
            q = c[::-1]
            if q[0][0] == plus: yield 'order', [(n.a, n.b, line(q))]
        for i in range(1, len(c) - 1):                              # a + (b + c)
            for j in range(i + 2, len(c) + 1):
                o = c[i][0]; inner = [(plus if x[0] == o or plus == '*' else '-', x[1]) for x in c[i:j]]
                if o == plus: inner = [(x[0], x[1]) for x in c[i:j]]
                yield 'group', [(n.a, n.b, line(c[:i]) + f' {o} ({line(inner)})' + ''.join(f' {x[0]} {text(x)}' for x in c[j:]))]
        last = c[-1][1]
        if last.k == 'paren' and last.c[0].k == 'bin' and PREC.get(last.c[0].op) == p: yield 'group', [(n.a, n.b, line(c[:-1]) + ''.join(f' {x[0] if c[-1][0] == plus else ("-" if x[0] == plus else plus)} {text(x)}' for x in s.chain(last.c[0], ('+', '-') if plus == '+' else ('*',))))]
    def function(s, n, op, up):
        f, a = n.c[0].op, n.c[1:]; t = s.T; cast = up is not None and up.k == 'cast' and up.op == 'float'; m = up if cast else n
        if len(a) == 2 and f in ('vec3_dot', 'V_MIN', 'V_MAX', 'min', 'max', 'vec3_dist', 'vec3_dist_squared') and s.pure(a[0]) and s.pure(a[1]): yield 'args', [(n.a, n.b, f'{f}({t(a[1])}, {t(a[0])})')]
        if f in ('fabs', 'sqrt') and len(a) == 1:
            if cast: yield 'math', [(m.a, m.b, f'{f}f({t(a[0])})')]
        if f in ('fabsf', 'sqrtf'): yield 'math', [(n.a, n.b, f'(float){f[:-1]}({t(a[0])})')]
        if f in ('V_MIN', 'V_MAX') and len(a) == 2:
            o = '<' if f == 'V_MIN' else '>'; yield 'minmax', [(n.a, n.b, f'({t(a[0])} {o} {t(a[1])} ? {t(a[0])} : {t(a[1])})')]; yield 'minmax', [(n.a, n.b, f'({t(a[1])} {FLIP[o]} {t(a[0])} ? {t(a[0])} : {t(a[1])})')]
        if f == 'vec3_dot' and len(a) == 2 and s.S(a[0]) == s.S(a[1]): yield 'vector', [(n.a, n.b, f'{s.W(a[0], 14)}.length_squared()')]; yield 'vector', [(n.a, n.b, f'vec3_length_squared({t(a[0])})')]
        if f == 'vec3_length_squared': yield 'vector', [(n.a, n.b, f'vec3_dot({t(a[0])}, {t(a[0])})')]; yield 'vector', [(n.a, n.b, f'{s.W(a[0], 14)}.length_squared()')]
        if f in ('vec3_dist', 'vec3_dist_squared') and len(a) == 2: yield 'vector', [(n.a, n.b, f'{s.W(a[0], 14)}.{f[5:]}({t(a[1])})')]; yield 'vector', [(n.a, n.b, f'({t(a[0])} - {t(a[1])}).length{f[9:]}()')]
        if f == 'vec3_normalize' and a[0].k == 'un' and a[0].op == '&': yield 'vector', [(n.a, n.b, f'{s.W(a[0].c[0], 14)}.normalize()')]
    def accessor(s, n, up):
        k = s.know
        if n.k == 'call':
            f = n.c[0]; a = n.c[1:]
            if f.k in ('field', 'id') and f.op in k['get'] and not a and k['one'].get(f.op): base = s.t[f.a:f.b - len(f.op)] if f.k == 'field' else ''; yield 'accessor', [(n.a, n.b, base + k['get'][f.op])]
            if f.k in ('field', 'id') and f.op in k['set'] and len(a) == 1 and up.k == 'expr' and f.op not in MUT: base = s.t[f.a:f.b - len(f.op)] if f.k == 'field' else ''; yield 'accessor', [(n.a, n.b, f'{base}{k["set"][f.op]} = {s.T(a[0])}')]
            if f.k == 'field' and s.ty(f.c[0]).rstrip(' *') == 'vec3_t':
                o = s.T(f.c[0]) if f.x == '.' else '*' + s.W(f.c[0], 13); w = s.W(f.c[0], 14) if f.x == '.' else f'(*{s.T(f.c[0])})'; i = f.op; x = s.T(a[0]) if a else ''
                if i == 'length_squared': yield 'vector', [(n.a, n.b, f'vec3_dot({o}, {o})')]
                if i == 'length_squared' and f.c[0].k == 'paren' and f.c[0].c[0].k == 'bin' and f.c[0].c[0].op == '-': p, q = f.c[0].c[0].c; yield 'vector', [(n.a, n.b, f'{s.W(p, 14)}.dist_squared({s.T(q)})')]; yield 'vector', [(n.a, n.b, f'vec3_dist_squared({s.T(p)}, {s.T(q)})')]
                if i == 'length' and f.c[0].k == 'paren' and f.c[0].c[0].k == 'bin' and f.c[0].c[0].op == '-': p, q = f.c[0].c[0].c; yield 'vector', [(n.a, n.b, f'{s.W(p, 14)}.dist({s.T(q)})')]
                if i == 'length': yield 'vector', [(n.a, n.b, f'(float)sqrt({s.T(f)}_squared())')]
                if i in ('dist', 'dist_squared'): yield 'vector', [(n.a, n.b, f'({o} - {s.W(a[0], 12)}).length{i[4:]}()')]; yield 'args', [(n.a, n.b, f'{s.W(a[0], 14)}.{i}({o})')]
                if i == 'dist_squared': yield 'vector', [(n.a, n.b, f'vec3_dist_squared({o}, {x})')]
                if up.k == 'expr':
                    if i == 'normalize': yield 'vector', [(n.a, n.b, f'vec3_normalize(&{o})' if f.x == '.' else f'vec3_normalize({s.T(f.c[0])})')]
                    for m, z in (('add', '+='), ('sub', '-='), ('mul', '*='), ('div', '/=')):
                        if i == m: yield 'vector', [(n.a, n.b, f'{o} {z} {x}')]
                    if i == 'reset': yield 'vector', [(n.a, n.b, f'{w}.set(0.0f, 0.0f, 0.0f)')]
                    if i == 'negate': yield 'vector', [(n.a, n.b, f'{o} = -{w}')]
                    for m, z in (('addm', '+'), ('subm', '-'), ('mulm', '*')):
                        if i == m: yield 'vector', [(n.a, n.b, f'{o} = {x} {z} {s.T(a[1])}')]
        elif n.k == 'field' and s.S(n) in k['far'] and not (up is not None and (up.k == 'assign' and up.c[0] is n or up.k == 'post' or up.k == 'un' and up.op in ('&', '++', '--'))):
            for g in k['far'][s.S(n)][:3]:
                yield 'getter', [(n.a, n.b, f'{g}()')]; every = [q for q in s.tree.walk() if q.k == 'field' and s.S(q) == s.S(n)]
                if len(every) > 1 and every[0] is n: yield 'getter', [(q.a, q.b, f'{g}()') for q in every]
        elif n.op in k['mem'] and not (up is not None and (up.k == 'call' and up.c[0] is n or up.k == 'assign' and up.c[0] is n and up.op != '=' or up.k in ('post', 'item') or up.k == 'un' and up.op in ('&', '++', '--'))) and id(n) not in s.bind:
            base = s.t[n.a:n.b - len(n.op)] if n.k == 'field' else ''
            if up is not None and up.k == 'assign' and up.c[0] is n:
                for g in k['put'].get(n.op, ())[:3]:
                    if up.up.k == 'expr': yield 'accessor', [(up.a, up.b, f'{base}{g}({s.T(up.c[1])})')]
            else:
                for g in k['mem'][n.op][:3]: yield 'accessor', [(n.a, n.b, f'{base}{g}()')]

    # ---- branches
    def target(s, n):
        c = s.stmts(n); return c[0].c[0] if len(c) == 1 and c[0].k == 'expr' and c[0].c[0].k == 'assign' and c[0].c[0].op == '=' else None
    def cond(s, n):
        """text of a condition as operand of && """
        return f'({s.T(n)})' if n.k in ('assign', 'cond') or n.k == 'bin' and n.op == '||' else s.T(n)
    def branches(s):
        for b in s.blocks():
            sw = b.up is not None and b.up.k == 'switch'
            for k, n in enumerate(b.c):
                i = s.ind(n); after = b.c[k + 1:]; prev = b.c[k - 1] if k else None
                if n.k == 'expr' and n.c[0].k == 'assign' and n.c[0].op == '=':
                    q = n.c[0]; r = q.c[1].c[0] if q.c[1].k == 'paren' else q.c[1]; l = s.T(q.c[0])
                    if r.k == 'cond' and s.pure(q.c[0]):
                        c, x, y = r.c; ct = s.T(c.c[0] if c.k == 'paren' else c); no = s.notof(c)
                        yield 'ternary', [(n.a, n.b, f'if ({ct})\n{i}\t{l} = {s.T(x)};\n{i}else\n{i}\t{l} = {s.T(y)};')]; yield 'ternary', [(n.a, n.b, f'if ({no})\n{i}\t{l} = {s.T(y)};\n{i}else\n{i}\t{l} = {s.T(x)};')]
                        if s.spec(y) and not any(clash(s.loc(q.c[0]), z, s.exposed) for z in s.eff(c)[0] | s.eff(x)[0]) and not s.eff(c)[2]: yield 'ternary', [(n.a, n.b, f'{l} = {s.T(y)};\n{i}if ({ct})\n{i}\t{l} = {s.T(x)};')]
                        if s.spec(x) and not any(clash(s.loc(q.c[0]), z, s.exposed) for z in s.eff(c)[0] | s.eff(y)[0]) and not s.eff(c)[2]: yield 'ternary', [(n.a, n.b, f'{l} = {s.T(x)};\n{i}if ({no})\n{i}\t{l} = {s.T(y)};')]
                    if s.ty(q.c[0]) == 'bool' and s.ty(r) in ('bool', '') and r.k in ('bin', 'un', 'call') : yield 'ternary', [(n.a, n.b, f'if ({s.T(r)})\n{i}\t{l} = true;\n{i}else\n{i}\t{l} = false;')]; yield 'ternary', [(n.a, n.b, f'{l} = ({s.T(r)}) ? true : false;')]
                if n.k == 'decl' and len(n.c) == 1 and n.c[0].c and '&' not in n.c[0].x[0]:
                    it = n.c[0]; r = it.c[0].c[0] if it.c[0].k == 'paren' else it.c[0]
                    if r.k == 'cond' and it.x[2] == '=':
                        c, x, y = r.c; v = s.bind[id(it)]; ct = s.T(c.c[0] if c.k == 'paren' else c); yield 'ternary', [(n.a, n.b, f'{s.dtext(v)}\n{i}if ({ct})\n{i}\t{v.name} = {s.T(x)};\n{i}else\n{i}\t{v.name} = {s.T(y)};')]
                        if s.spec(y) and s.pure(x): yield 'ternary', [(n.a, n.b, f'{s.dtext(v, " = " + s.T(y))}\n{i}if ({ct})\n{i}\t{v.name} = {s.T(x)};')]
                if n.k != 'if': continue
                c, x = n.c[0], n.c[1]; y = n.c[2] if len(n.c) > 2 else None; no = s.notof(c); ct = s.T(c)
                if y is not None:
                    yield 'else', [(n.a, n.b, f'if ({no}) {s.wrap(y, i)} else {s.wrap(x, i)}')]
                    p, q = s.target(x), s.target(y)
                    if p and q and s.S(p.c[0]) == s.S(q.c[0]) and s.pure(p.c[0]):
                        l = s.T(p.c[0]); yield 'ternary', [(n.a, n.b, f'{l} = {s.paren(ct)} ? {s.W(p.c[1], 3)} : {s.W(q.c[1], 3)};')]; L = s.loc(p.c[0])
                        if s.S(p.c[1]) in ('true', '1') and s.S(q.c[1]) in ('false', '0'): yield 'ternary', [(n.a, n.b, f'{l} = {ct};')]
                        if s.S(p.c[1]) in ('false', '0') and s.S(q.c[1]) in ('true', '1'): yield 'ternary', [(n.a, n.b, f'{l} = {no};')]
                        if L and s.spec(q.c[1]) and not s.eff(c)[2] and not any(clash(L, z, s.exposed) for z in s.eff(c)[0] | s.eff(p.c[1])[0]): yield 'ternary', [(n.a, n.b, f'{l} = {s.T(q.c[1])};\n{i}if ({ct})\n{i}\t{s.T(p)};')]
                        if L and s.spec(p.c[1]) and not s.eff(c)[2] and not any(clash(L, z, s.exposed) for z in s.eff(c)[0] | s.eff(q.c[1])[0]): yield 'ternary', [(n.a, n.b, f'{l} = {s.T(p.c[1])};\n{i}if ({no})\n{i}\t{s.T(q)};')]
                    cx, cy = s.stmts(x), s.stmts(y)
                    if len(cx) == len(cy) == 1 and cx[0].k == cy[0].k == 'expr' and cx[0].c[0].k == cy[0].c[0].k == 'call' and len(cx[0].c[0].c) == len(cy[0].c[0].c):
                        p, q = cx[0].c[0], cy[0].c[0]; df = [z for z in range(len(p.c)) if s.S(p.c[z]) != s.S(q.c[z])]
                        if len(df) == 1 and df[0]: yield 'cond', [(n.a, n.b, s.t[p.a:p.c[df[0]].a] + f'{s.paren(ct)} ? {s.W(p.c[df[0]], 3)} : {s.W(q.c[df[0]], 3)}' + s.t[p.c[df[0]].b:p.b] + ';')]
                    if cx and cy and s.S(cx[-1]) == s.S(cy[-1]) and cx[-1].k != 'decl' and not s.hasdecl(x) and not s.hasdecl(y) and len(cx) + len(cy) > 2:
                        w = f'{s.re(cx[-1], i, 0)}'
                        if len(cx) > 1 and len(cy) > 1: yield 'tail', [(n.a, n.b, f'if ({ct}) {s.wrap(x, i, drop=1)} else {s.wrap(y, i, drop=1)}\n{i}{w}')]
                        elif len(cx) > 1: yield 'tail', [(n.a, n.b, f'if ({ct}) {s.wrap(x, i, drop=1)}\n{i}{w}')]
                        else: yield 'tail', [(n.a, n.b, f'if ({no}) {s.wrap(y, i, drop=1)}\n{i}{w}')]
                    if cx and cy and s.S(cx[0]) == s.S(cy[0]) and cx[0].k == 'expr' and s.free(s.eff(cx[0]), s.eff(c)) and len(cx) > 1 and len(cy) > 1: yield 'tail', [(n.a, n.b, f'{s.re(cx[0], i, 0)}\n{i}if ({ct}) {{\n' + ''.join(f'{i}\t{s.re(q, i)}\n' for q in cx[1:]) + f'{i}}} else {{\n' + ''.join(f'{i}\t{s.re(q, i)}\n' for q in cy[1:]) + f'{i}}}')]
                    if after and after[0].k in ('expr', 'return') and not s.ends(x) and not s.ends(y) and not sw: w = s.T(after[0]); yield 'tail2', [(n.a, after[0].b, f'if ({ct}) {s.wrap(x, i, w)} else {s.wrap(y, i, w)}')]
                    if s.ends(x) and not s.hasdecl(y): yield 'elseless', [(n.a, n.b, f'if ({ct}) {s.wrap(x, i)}\n{i}{s.flat(y, i)}')]
                    if s.ends(y) and not s.hasdecl(x): yield 'elseless', [(n.a, n.b, f'if ({no}) {s.wrap(y, i)}\n{i}{s.flat(x, i)}')]
                    if y.k == 'if' and s.S(y.c[1]) == s.S(x): yield 'andor', [(n.a, n.b, f'if ({ct} || {s.T(y.c[0])}) {s.wrap(x, i)}' + (f' else {s.wrap(y.c[2], i)}' if len(y.c) > 2 else ''))]
                    if len(cy) == 1 and cy[0].k == 'if' and y.k == 'block': yield 'elseif', [(y.a, y.b, s.re(cy[0], i, 0))]
                    if y.k == 'if': yield 'elseif', [(y.a, y.b, f'{{\n{i}\t{s.T(y).replace(chr(10), chr(10) + chr(9))}\n{i}}}')]
                else:
                    cx = s.stmts(x)
                    if c.k == 'bin' and c.op == '&&':
                        z = c
                        while z.k == 'bin' and z.op == '&&':
                            l, r = z.c; yield 'nest', [(n.a, n.b, f'if ({s.t[c.a:l.b]}) {{\n{i}\tif ({s.t[r.a:c.b]}) {s.wrap(x, i + chr(9))}\n{i}}}')]; z = l
                    if c.k == 'bin' and c.op == '||' and s.ends(x) and len(cx) == 1: yield 'nest', [(n.a, n.b, f'if ({s.T(c.c[0])})\n{i}\t{s.T(cx[0])}\n{i}if ({s.T(c.c[1])})\n{i}\t{s.T(cx[0])}')]
                    if len(cx) == 1 and cx[0].k == 'if' and len(cx[0].c) == 2: yield 'nest', [(n.a, n.b, f'if ({s.cond(c)} && {s.cond(cx[0].c[0])}) {s.wrap(cx[0].c[1], i)}')]
                    if after and after[0].k == 'if' and len(after[0].c) == 2 and s.ends(x) and s.S(after[0].c[1]) == s.S(x): yield 'andor', [(n.a, after[0].b, f'if ({s.T(c)} || {s.T(after[0].c[0])}) {s.wrap(x, i)}')]
                    if s.ends(x) and after and not sw:
                        end = after[-1]; inside = ''.join(f'{i}\t{s.re(q, i)}\n' for q in after)
                        yield 'elseless', [(n.a, end.b, f'if ({ct}) {s.wrap(x, i)} else {{\n{inside}{i}}}')]
                        j = s.jumpend(b)
                        if j and s.S(cx[-1]).rstrip(';') == j and not (j == 'return' and cx[-1].c):
                            if len(cx) == 1: yield 'early', [(n.a, end.b, f'if ({no}) {{\n{inside}{i}}}')]
                        if s.ends(b): yield 'early', [(n.a, end.b, f'if ({no}) {{\n{inside}{i}}}\n{i}{s.flat(x, i)}')]
                        if s.ends(b) and s.S(after[-1]) == s.S(cx[-1]) and len(cx) == 1 and len(after) > 1: yield 'early', [(n.a, end.b, f'if ({no}) {{\n' + ''.join(f'{i}\t{s.re(q, i)}\n' for q in after[:-1]) + f'{i}}}\n{i}{s.T(after[-1])}')]
                    if s.jumpend(b) and n is b.c[-1] and not sw: yield 'early', [(n.a, n.b, f'if ({no})\n{i}\t{s.jumpend(b)};\n{i}{s.flat(x, i)}')]
                    if len(after) == 1 and after[0].k == 'return' and not s.ends(x) and not sw: yield 'early', [(n.a, n.b, f'if ({no})\n{i}\t{s.T(after[0])}\n{i}{s.flat(x, i)}')]
                    if s.ends(x) and len(after) == 1 and s.ends(b) and s.stmts(x) and after[0].k == 'return' and len(cx) == 1: yield 'else', [(n.a, after[0].b, f'if ({no})\n{i}\t{s.T(after[0])}\n{i}{s.T(cx[0])}')]
                    p = s.target(x)
                    if p:
                        l, r = p.c; L = s.loc(l); q = prev.c[0] if prev is not None and prev.k == 'expr' and prev.c[0].k == 'assign' and prev.c[0].op == '=' else None
                        if q and s.S(q.c[0]) == s.S(l) and L and not any(clash(L, z, s.exposed) for z in s.eff(c)[0] | s.eff(r)[0]) and s.pure(q.c[1]):
                            yield 'ternary', [(prev.a, n.b, f'{s.T(l)} = {s.paren(ct)} ? {s.W(r, 3)} : {s.W(q.c[1], 3)};')]; yield 'ternary', [(prev.a, n.b, f'if ({ct})\n{i}\t{s.T(p)};\n{i}else\n{i}\t{s.T(q)};')]; yield 'ternary', [(prev.a, n.b, f'if ({no})\n{i}\t{s.T(q)};\n{i}else\n{i}\t{s.T(p)};')]
                        if prev is not None and prev.k == 'decl' and len(prev.c) == 1 and prev.c[0].op == s.S(l) and prev.c[0].c and L and not any(clash(L, z, s.exposed) for z in s.eff(c)[0] | s.eff(r)[0]): v = s.bind[id(prev.c[0])]; yield 'ternary', [(prev.a, n.b, s.dtext(v, f' = {s.paren(ct)} ? {s.W(r, 3)} : {s.W(prev.c[0].c[0], 3)}'))]; yield 'ternary', [(prev.a, n.b, f'{s.dtext(v)}\n{i}if ({ct})\n{i}\t{v.name} = {s.T(r)};\n{i}else\n{i}\t{v.name} = {s.T(prev.c[0].c[0])};')]
                        d = c.c[0] if c.k == 'paren' else c
                        if d.k == 'bin' and d.op in ('<', '>', '<=', '>=') and s.ty(l) in ('float', 'double', 'int'):
                            m, o = d.c
                            if {s.S(m), s.S(o)} == {s.S(l), s.S(r)}:
                                big = (s.S(m) == s.S(l)) == (d.op[0] == '>'); f = 'V_MIN' if big else 'V_MAX'
                                if s.ty(l) != 'int': yield 'minmax', [(n.a, n.b, f'{s.T(l)} = {f}({s.T(l)}, {s.T(r)});')]; yield 'minmax', [(n.a, n.b, f'{s.T(l)} = {f}({s.T(r)}, {s.T(l)});')]
                                yield 'minmax', [(n.a, n.b, f'{s.T(l)} = {s.T(l)} {">" if big else "<"} {s.T(r)} ? {s.T(r)} : {s.T(l)};')]
                            if s.S(o) in ('0', '0.0f') and s.S(m) == s.S(l) and d.op[0] == '<' and r.k == 'un' and r.op == '-' and s.S(r.c[0]) == s.S(l): yield 'math', [(n.a, n.b, f'{s.T(l)} = (float)fabs({s.T(l)});')]
    def jumpend(s, b):
        """'return' or 'continue' when falling out of block b does that"""
        if b is s.tree: return 'return' if s.ret in ('void', '') else ''
        u = b.up
        if u is None: return ''
        if u.k == 'for' and u.c[3] is b or u.k == 'while' and u.c[1] is b: return 'continue'
        if u.k == 'if' and u.up is not None and u.up.k == 'block' and u is u.up.c[-1] and not (u.up.up is not None and u.up.up.k == 'switch'): return s.jumpend(u.up)
        return ''
    def returns(s):
        for b in s.blocks():
            for k, n in enumerate(b.c):
                i = s.ind(n)
                if n.k == 'return' and n.c:
                    e = n.c[0]; r = e.c[0] if e.k == 'paren' else e; t = s.ty(r)
                    if r.k == 'cond': c, x, y = r.c; c = c.c[0] if c.k == 'paren' else c; yield 'return', [(n.a, n.b, f'if ({s.T(c)})\n{i}\treturn {s.T(x)};\n{i}return {s.T(y)};')]; yield 'return', [(n.a, n.b, f'if ({s.notof(c)})\n{i}\treturn {s.T(y)};\n{i}return {s.T(x)};')]; yield 'return', [(n.a, n.b, f'if ({s.T(c)})\n{i}\treturn {s.T(x)};\n{i}else\n{i}\treturn {s.T(y)};')]
                    elif s.ret in ('bool', 'int', 'BOOL', 'unsigned char') and not (r.k == 'id' and s.S(r) in ('true', 'false')) and (t == 'bool' or r.k == 'bin' and r.op in (*NEG, '&&', '||') or r.k == 'un' and r.op == '!'):
                        y, z = ('true', 'false') if s.ret == 'bool' else ('1', '0'); yield 'return', [(n.a, n.b, f'if ({s.T(r)})\n{i}\treturn {y};\n{i}return {z};')]; yield 'return', [(n.a, n.b, f'if ({s.notof(r)})\n{i}\treturn {z};\n{i}return {y};')]; yield 'return', [(n.a, n.b, f'return ({s.T(r)}) ? {y} : {z};')]
                        if r.k == 'bin' and r.op == '&&': yield 'return', [(n.a, n.b, f'if ({s.notof(r.c[0])})\n{i}\treturn {z};\n{i}return {s.T(r.c[1])};')]
                if n.k == 'if' and len(s.stmts(n.c[1])) == 1 and s.stmts(n.c[1])[0].k == 'return' and s.stmts(n.c[1])[0].c:
                    x = s.stmts(n.c[1])[0]; y = s.stmts(n.c[2])[0] if len(n.c) > 2 and len(s.stmts(n.c[2])) == 1 else b.c[k + 1] if len(n.c) == 2 and k + 1 < len(b.c) else None
                    if y is not None and y.k == 'return' and y.c:
                        p, q = s.S(x.c[0]), s.S(y.c[0]); yield 'return', [(n.a, max(n.b, y.b), f'return {s.paren(s.T(n.c[0]))} ? {s.W(x.c[0], 3)} : {s.W(y.c[0], 3)};')]
                        if (p, q) in (('true', 'false'), ('1', '0')): yield 'return', [(n.a, max(n.b, y.b), f'return {s.T(n.c[0])};')]
                        if (p, q) in (('false', 'true'), ('0', '1')): yield 'return', [(n.a, max(n.b, y.b), f'return {s.notof(n.c[0])};')]
        r = [n for n in s.tree.walk() if n.k == 'return' and n.c]            # one exit with a result variable and back
        if s.ret in NUMERIC and 1 < len(r) <= 3 and s.tree.c and s.tree.c[-1] is r[-1] and s.pure(r[-1].c[0]) and all(s.eff(q.c[0])[0] == frozenset() for q in r[-1:]):
            n = s.tree.c[-2] if len(s.tree.c) > 1 else None
            if n is not None and n.k == 'if' and len(n.c) == 2 and s.ends(n.c[1]) and s.stmts(n.c[1])[-1].k == 'return' and len(r) == 2:
                v = s.new('result'); p, j = s.top(s.tree); x = s.stmts(n.c[1])[-1]; yield 'result', [(p, p, f'\n{j}{s.ret} {v} = {s.T(r[-1].c[0])};'), (x.a, x.b, f'{v} = {s.T(x.c[0])};'), (r[-1].a, r[-1].b, f'return {v};')]

    # ---- loops
    def loops(s):
        for b in s.blocks():
            for k, n in enumerate(b.c):
                if n.k not in ('for', 'while', 'do'): continue
                i = s.ind(n); body = n.c[3] if n.k == 'for' else n.c[1]; prev = b.c[k - 1] if k else None; cont = any(q.k == 'continue' for q in body.walk())
                if n.k == 'for':
                    I, C, S, _ = n.c; init = '' if I.k == 'none' else s.T(I) + ';'; c = '' if C.k == 'none' else s.T(C); step = '' if S.k == 'none' else s.T(S) + ';'
                    if init:
                        yield 'loop', [(n.a, n.b, f'{init}\n{i}for (; {c}; {s.T(S)}) {s.wrap(body, i)}')]
                    if not cont or not step:
                        pre = f'{init}\n{i}' if init else ''
                        yield 'loop', [(n.a, n.b, f'{pre}while ({c or "1"}) {s.wrap(body, i, step)}')]
                        if c:
                            yield 'loop', [(n.a, n.b, f'{pre}if ({c}) {{\n{i}\tdo {s.wrap(body, i + chr(9), step)} while ({c});\n{i}}}')]
                            v = I.c[0] if I.k == 'assign' else None
                            if I.k == 'assign' and C.k == 'bin' and C.op in ('<', '!=') and I.c[1].k == 'num' and C.c[1].k == 'num' and int(I.c[1].op, 0) < int(C.c[1].op, 0): yield 'loop', [(n.a, n.b, f'{pre}do {s.wrap(body, i, step)} while ({c});')]
                    if C.k == 'bin' and C.op == '!=' and s.pure(C) and S.k in ('post', 'un') and S.op == '++' and s.S(S.c[0]) == s.S(C.c[0]): yield 'bound', [(C.a, C.b, f'{s.T(C.c[0])} < {s.T(C.c[1])}')]
                    if C.k == 'bin' and C.op == '<' and s.pure(C) and S.k in ('post', 'un') and s.S(S.c[0]) == s.S(C.c[0]) and I.k in ('assign', 'decl'):
                        yield 'bound', [(C.a, C.b, f'{s.T(C.c[0])} != {s.T(C.c[1])}')]
                        if I.k == 'assign': yield 'guard', [(n.a, n.b, f'if ({s.T(C.c[1])} > {s.T(I.c[1])}) {{\n{i}\t{s.re(n, i)}\n{i}}}')]
                    if prev is not None and prev.k == 'expr' and prev.c[0].k == 'assign' and I.k == 'none': yield 'loop', [(prev.a, prev.b, ''), (I.a, I.b, s.T(prev.c[0]))]
                    yield from s.walkptr(n, I, C, S, body, i)
                elif n.k == 'while':
                    c = n.c[0]; st = s.stmts(body); last = st[-1] if st else None; ct = s.T(c)
                    if ct in ('1', 'true') and st and st[0].k == 'if' and len(st[0].c) == 2 and s.S(st[0].c[1]).strip('{} ') == 'break;': yield 'loop', [(n.a, n.b, f'while ({s.notof(st[0].c[0])}) {{\n' + ''.join(f'{i}\t{s.re(q, i)}\n' for q in st[1:]) + f'{i}}}')]
                    if last is not None and last.k == 'expr' and (last.c[0].k in ('assign', 'post', 'un')) and not cont and len(st) > 1:
                        head = '' ; a = n.a
                        if prev is not None and prev.k == 'expr' and prev.c[0].k == 'assign' and s.S(prev.c[0].c[0]) in s.S(c): head = s.T(prev.c[0]); a = prev.a
                        yield 'loop', [(a, n.b, f'for ({head}; {ct}; {s.T(last.c[0])}) {s.wrap(body, i, drop=1)}')]
                    if ct not in ('1', 'true'):
                        if not cont and s.pure(c): yield 'loop', [(n.a, n.b, f'if ({ct}) {{\n{i}\tdo {s.wrap(body, i + chr(9))} while ({ct});\n{i}}}')]
                    p = c.c[0] if c.k == 'bin' and c.op == '!=' and c.c[0].k == 'paren' and c.c[0].c[0].k == 'assign' else None
                    if p and not cont: q = p.c[0]; l = s.T(q.c[0]); yield 'loop', [(n.a, n.b, f'for ({s.T(q)}; {l}; {s.T(q)}) {s.wrap(body, i)}')]
                if n.k == 'do' and b.up is not None and b.up.k == 'if' and len(b.up.c) == 2 and len(b.c) == 1 and s.S(b.up.c[0]) == s.S(n.c[0]) and not cont: u = b.up; yield 'loop', [(u.a, u.b, f'while ({s.T(n.c[0])}) {s.wrap(body, s.ind(u))}')]
    def walkptr(s, n, I, C, S, body, i):
        """for (i = 0; i < n; i++) .. a[i] ..  with a pointer that walks, and back"""
        v = I.c[0] if I.k == 'assign' else I.c[0] if I.k == 'decl' and len(I.c) == 1 else None
        if v is None or S.k == 'none' or not (S.k in ('post', 'un') and S.op == '++') or s.S(I.c[1] if I.k == 'assign' else v.c[0] if v.c else v) != '0': return
        V = s.bind.get(id(v)); arrays = {}
        if V is None: return
        for q in body.walk():
            if q.k == 'index' and s.S(q.c[1]) == V.name and s.pure(q.c[0]): arrays.setdefault(s.S(q.c[0]), []).append(q)
        w = s.eff(body)
        for x, qs in arrays.items():
            t = s.ty(qs[0]); e = s.eff(qs[0].c[0])[0]
            if not t or '[' in t or any(clash(p, r, s.exposed) for p in w[1] for r in e): continue
            p = s.new('p'); pt = f'{t}{"" if t[-1] == "*" else " "}*'; rep = [((q.a, q.up.b, f'{p}->{q.up.op}') if q.up.k == 'field' and q.up.x == '.' and q.up.c[0] is q else (q.a, q.b, f'(*{p})' if q.up.k in ('field', 'index', 'post') else f'*{p}')) for q in qs]
            yield 'walk', [(n.a, n.a, f'{pt}{p} = {x};\n{i}'), (S.b, S.b, f', {p}++'), *rep]
            others = [q for q in V.uses if body.a <= q.a < body.b and not any(q.up is z for z in qs)]
            if not others and C.k == 'bin' and C.op == '<' and s.S(C.c[0]) == V.name: yield 'walk', [(I.a, I.b, f'{pt}{p} = {x}'), (C.a, C.b, f'{p} < {x} + {s.W(C.c[1], 12)}'), (S.a, S.b, f'{p}++'), *rep]

    # ---- assignments
    def assigns(s):
        for b in s.blocks():
            for k, n in enumerate(b.c):
                if n.k == 'decl' and len(n.c) == 1 and n.c[0].c and n.c[0].x[2] == '=' and '&' not in n.c[0].x[0] and not n.c[0].x[1]:
                    v = s.bind[id(n.c[0])]; e = n.c[0].c[0]; i = s.ind(n)
                    if e.k == 'bin' and e.op in ('+', '-', '*', '/', '|', '&') and s.ty(e) in (*NUMERIC, *VEC) and s.ty(e) not in ('bool',) and not v.ptr and 'const' not in n.op: yield 'steps', [(n.a, n.b, f'{s.dtext(v, " = " + s.T(e.c[0]))}\n{i}{v.name} {e.op}= {s.T(e.c[1].c[0] if e.c[1].k == "paren" else e.c[1])};')]
                    q = b.c[k + 1] if k + 1 < len(b.c) else None
                    if q is not None and q.k == 'expr' and q.c[0].k == 'assign' and q.c[0].op in ('+=', '-=', '*=', '/=') and s.S(q.c[0].c[0]) == v.name and v.name not in {z.op for z in q.c[0].c[1].walk() if z.k == 'id'}: o = q.c[0].op[0]; yield 'steps', [(n.a, q.b, s.dtext(v, f' = {s.W(e, PREC[o])} {o} {s.W(q.c[0].c[1], PREC[o] + 1)}'))]
                if n.k != 'expr' or n.c[0].k != 'assign': continue
                q = n.c[0]; l, r = q.c; L = s.T(l); i = s.ind(n)
                if q.op != '=':
                    if s.pure(l) and q.op[:-1] in PREC: o = q.op[:-1]; yield 'compound', [(q.a, q.b, f'{L} = {L} {o} {s.W(r, PREC[o] + 1)}')]
                    if q.op == '+=' and s.pure(l) and s.pure(r) and s.ty(l)[-1:] != '*': yield 'compound', [(q.a, q.b, f'{L} = {s.W(r, 11)} + {L}')]
                    if q.op == '*=' and s.pure(l) and s.pure(r) and s.ty(l) not in VEC: yield 'compound', [(q.a, q.b, f'{L} = {s.W(r, 12)} * {L}')]
                    c = r.c[0] if r.k == 'paren' else r
                    if q.op in ('+=', '-=') and c.k == 'bin' and c.op in ('+', '-') and s.pure(l) and s.pure(r) and not any(clash(s.loc(l) or ('M', '', ('*',)), z, s.exposed) for z in s.eff(r)[0]): o = q.op if c.op == '+' else {'+=': '-=', '-=': '+='}[q.op]; yield 'steps', [(n.a, n.b, f'{L} {q.op} {s.T(c.c[0])};\n{i}{L} {o} {s.T(c.c[1])};')]
                    if q.op in ('*=', '/=') and c.k == 'bin' and c.op == '*' and s.pure(l) and s.pure(r): yield 'steps', [(n.a, n.b, f'{L} {q.op} {s.T(c.c[0])};\n{i}{L} {q.op} {s.T(c.c[1])};')]
                    p = b.c[k + 1] if k + 1 < len(b.c) else None
                    if p is not None and p.k == 'expr' and p.c[0].k == 'assign' and p.c[0].op == q.op and s.S(p.c[0].c[0]) == s.S(l) and s.pure(l): yield 'steps', [(n.a, p.b, f'{L} {q.op} {s.W(r, 12)} {"*" if q.op[0] in "*/" else "+"} {s.W(p.c[0].c[1], 12)};')]
                    continue
                c = r.c[0] if r.k == 'paren' else r
                if c.k == 'bin' and s.pure(l) and c.op in ('+', '-', '*', '/', '|', '&', '^', '<<', '>>', '%'):
                    x, y = c.c; y0 = y.c[0] if y.k == 'paren' else y; first = c
                    while first.k == 'bin' and first.op in ({'+': '+-', '-': '+-', '*': '*'}.get(c.op, c.op)): first = first.c[0]
                    if s.S(x) == s.S(l): yield 'compound', [(q.a, q.b, f'{L} {c.op}= {s.T(y0)}')]
                    elif s.S(first) == s.S(l) and c.op in ('+', '-') and s.pure(r):
                        t = s.chain(c, ('+', '-')); o = t[1][0]; yield 'compound', [(q.a, q.b, f'{L} {o}= ' + ''.join((f' {z[0] if o == "+" else ("-" if z[0] == "+" else "+")} ' if j else '') + s.W(z[1], 12) for j, z in enumerate(t[1:])))]
                    if c.op in ('+', '*', '|', '&') and s.S(y0) == s.S(l) and s.pure(x) and not (s.ty(l) in VEC and c.op == '*'): yield 'compound', [(q.a, q.b, f'{L} {c.op}= {s.T(x)}')]
                    lo = s.loc(l)
                    if lo and s.pure(r) and not any(clash(lo, z, s.exposed) for z in s.eff(y)[0]) and c.op in ('+', '-', '*', '/', '|') and s.S(x) != s.S(l): yield 'steps', [(n.a, n.b, f'{L} = {s.T(x)};\n{i}{L} {c.op}= {s.T(y0)};')]
                    if lo and s.pure(r) and c.op in ('+', '*') and not any(clash(lo, z, s.exposed) for z in s.eff(x)[0]) and s.S(y) != s.S(l) and s.ty(l) not in VEC: yield 'steps', [(n.a, n.b, f'{L} = {s.T(y0)};\n{i}{L} {c.op}= {s.T(x)};')]
                if r.k == 'assign' and r.op == '=' and s.pure(l) and s.pure(r.c[0]):
                    e = r
                    while e.k == 'assign': e = e.c[1]
                    M = s.T(r.c[0]); X = s.T(r.c[1])
                    if s.pure(e): yield 'both', [(n.a, n.b, f'{M} = {X};\n{i}{L} = {s.T(e)};')]; yield 'both', [(n.a, n.b, f'{L} = {s.T(e)};\n{i}{M} = {X};')]; yield 'both', [(n.a, n.b, f'{M} = {L} = {X};')]
                    yield 'both', [(n.a, n.b, f'{M} = {X};\n{i}{L} = {M};')]
                p = b.c[k + 1] if k + 1 < len(b.c) else None
                if p is not None and p.k == 'expr' and p.c[0].k == 'assign':
                    z = p.c[0]
                    if z.op == '=' and s.S(z.c[1]) == s.S(r) and s.pure(r) and r.k in ('num', 'id', 'field') and s.free(s.eff(n), s.eff(p)): yield 'both', [(n.a, p.b, f'{L} = {s.T(z)};')]; yield 'both', [(n.a, p.b, f'{s.T(z.c[0])} = {L} = {s.T(r)};')]
                    if z.op in ('+=', '-=', '*=', '/=', '|=') and s.S(z.c[0]) == s.S(l) and s.pure(l) and s.S(l) not in s.S(z.c[1]): o = z.op[0]; yield 'steps', [(n.a, p.b, f'{L} = {s.W(r, PREC[o])} {o} {s.W(z.c[1], PREC[o] + 1)};')]
                    if z.op == '=' and s.S(z.c[1]) == s.S(l) and s.pure(r) and l.k == 'id': yield 'both', [(p.c[0].c[1].a, p.c[0].c[1].b, s.T(r))]

    # ---- vectors as a whole and by component
    def vectors(s):
        for b in s.blocks():
            for k, n in enumerate(b.c):
                if n.k != 'expr': continue
                q = n.c[0]; i = s.ind(n); three = None; o = None
                if q.k == 'assign' and q.op == '=' and q.c[1].k == 'call' and q.c[1].c[0].op == 'vec3_t' and len(q.c[1].c) == 4 and s.ty(q.c[0]) in ('vec3_t', ''): o, three = q.c[0], q.c[1].c[1:]
                if q.k == 'call' and q.c[0].k == 'field' and q.c[0].op == 'set' and len(q.c) == 4 and s.ty(q.c[0].c[0]).rstrip(' *') == 'vec3_t': o, three = q.c[0].c[0], q.c[1:]
                if three:
                    dot = q.k == 'call' and q.c[0].x == '->'; O = f'(*{s.T(o)})' if dot else s.W(o, 14); a, c, d = map(s.T, three); st = f'*{s.W(o, 13)}' if dot else s.T(o)
                    yield 'vector', [(n.a, n.b, f'{st} = vec3_t({a}, {c}, {d});')]; yield 'vector', [(n.a, n.b, f'{s.W(o, 14)}{"->" if dot else "."}set({a}, {c}, {d});')]
                    L = ('M', s.S(o), ('*',)) if dot else s.loc(o)
                    if L and s.pure(o) and all(s.pure(z) for z in three) and not any(clash(L, r, s.exposed) for z in three for r in s.eff(z)[0]):
                        for w in ((0, 1, 2), (2, 1, 0), (0, 2, 1)): yield 'vector', [(n.a, n.b, ('\n' + i).join(f'{O}[{j}] = {(a, c, d)[j]};' for j in w))]
                        if a == d and a != c: yield 'vector', [(n.a, n.b, f'{O}[0] = {O}[2] = {a};\n{i}{O}[1] = {c};')]; yield 'vector', [(n.a, n.b, f'{O}[1] = {c};\n{i}{O}[0] = {O}[2] = {a};')]
                        if a == c == d: yield 'vector', [(n.a, n.b, f'{O}[0] = {O}[1] = {O}[2] = {a};')]
                        if a == c == d == '0.0f': yield 'vector', [(n.a, n.b, f'{s.W(o, 14)}{"->" if dot else "."}reset();')]
                    continue
                if k + 2 < len(b.c):                                        # v[0] = a; v[1] = b; v[2] = c;
                    c = b.c[k:k + 3]; got = {}
                    for z in c:
                        y = z.c[0] if z.k == 'expr' else None
                        if y is not None and y.k == 'assign' and y.op == '=' and y.c[0].k == 'index' and s.ty(y.c[0].c[0]) == 'vec3_t' and y.c[0].c[1].k == 'num' and s.pure(y.c[1]): got[y.c[0].c[1].op] = y
                    if set(got) == {'0', '1', '2'} and len({s.S(y.c[0].c[0]) for y in got.values()}) == 1:
                        o = got['0'].c[0].c[0]; a = [got[j].c[1] for j in '012']; L = s.loc(o)
                        if L and not any(clash(L, r, s.exposed) for z in a for r in s.eff(z)[0]): x = ', '.join(map(s.T, a)); yield 'vector', [(c[0].a, c[2].b, f'{s.W(o, 14)}.set({x});')]; yield 'vector', [(c[0].a, c[2].b, f'{s.T(o)} = vec3_t({x});')]
                if q.k == 'assign' and s.ty(q.c[0]) == 'vec3_t':
                    o = q.c[0]; O = s.W(o, 14); r = q.c[1]; m = {'+=': 'add', '-=': 'sub', '*=': 'mul', '/=': 'div'}.get(q.op)
                    if m: yield 'vector', [(q.a, q.b, f'{O}.{m}({s.T(r)})')]
                    if q.op == '=' and r.k == 'bin' and r.op in ('+', '-', '*') and s.ty(r.c[0]) == 'vec3_t': yield 'vector', [(q.a, q.b, f'{O}.{ {"+": "addm", "-": "subm", "*": "mulm"}[r.op] }({s.T(r.c[0])}, {s.T(r.c[1])})')]
                    if q.op == '=' and r.k == 'bin' and r.op == '-': yield 'vector', [(q.a, q.b, f'vec3_sub(&{O}, {s.T(r.c[0])}, {s.T(r.c[1])})')]
                    if q.op == '=' and r.k == 'bin' and r.op == '+' and s.S(r.c[0]) == s.S(o) and r.c[1].k == 'bin' and r.c[1].op == '*': yield 'vector', [(q.a, q.b, f'{O}.scaled_add({s.T(r.c[1].c[0])}, {s.T(r.c[1].c[1])})')]
                    if q.op == '=' and r.k == 'un' and r.op == '-' and s.S(r.c[0]) == s.S(o): yield 'vector', [(q.a, q.b, f'{O}.negate()')]; yield 'vector', [(q.a, q.b, f'{s.T(o)} *= -1.0f')]
                    if q.op == '=' and r.k == 'bin' and s.ty(r) == 'vec3_t' and r.op in ('+', '-') and s.pure(r) and s.pure(o) and s.loc(o) and not any(clash(s.loc(o), z, s.exposed) for z in s.eff(r)[0]) and r.c[0].k in ('id', 'field', 'index') and r.c[1].k in ('id', 'field', 'index'): yield 'vector', [(n.a, n.b, ('\n' + i).join(f'{O}[{j}] = {s.T(r.c[0])}[{j}] {r.op} {s.T(r.c[1])}[{j}];' for j in range(3)))]
                    if q.op == '=' and r.k in ('id', 'field', 'index') and s.pure(o) and s.pure(r): yield 'vector', [(n.a, n.b, ('\n' + i).join(f'{O}[{j}] = {s.T(r)}[{j}];' for j in range(3)))]

    # ---- switch and chains of if
    def switches(s):
        for b in s.blocks():
            for n in b.c:
                i = s.ind(n)
                if n.k == 'switch':
                    rows = []; x = n.c[0]; c = n.c[1].c if n.c[1].k == 'block' else []; ok = bool(c) and c[0].k == 'label' and s.pure(x)
                    for j, y in enumerate(c):
                        if y.k == 'label':
                            if not j or c[j - 1].k in ('break', 'return', 'continue'): rows.append(([], []))
                            elif c[j - 1].k != 'label': ok = False; break
                            rows[-1][0].append(s.S(y)[:-1].strip())
                        elif y.k == 'break': pass
                        elif y.k == 'block' and rows: rows[-1][1].extend(z for z in y.c if z.k != 'break')
                        else: rows[-1][1].append(y)
                    if ok and len(rows) <= 6 and not any(q.k == 'break' for _, y in rows for z in y for q in z.walk() if z.k not in ('for', 'while', 'do')):
                        last = [r for r in rows if 'default' in r[0]]; o = ''; X = s.W(x, 9)
                        for lab, y in [*(r for r in rows if r not in last), *last]:
                            t = ' || '.join(f'{X} == {l[4:].strip()}' for l in lab); bl = '{\n' + ''.join(f'{i}\t{s.re(z, i)}\n' for z in y) + i + '}'
                            if 'default' in lab: o += f' else {bl}' if y and o else ''
                            else: o += (' else ' if o else '') + f'if ({t}) {bl}'
                        if o: yield 'switch', [(n.a, n.b, o)]
                if n.k == 'if' and len(n.c) > 2 or n.k == 'if' and n.c[0].k == 'bin' and n.c[0].op in ('==', '||'):
                    rows, q, X = [], n, None
                    while q is not None:
                        if q.k != 'if': rows.append((None, q)); break
                        ts = [q.c[0]]
                        while ts[0].k == 'bin' and ts[0].op == '||': ts[:1] = ts[0].c
                        ts = [z.c[0] if z.k == 'paren' else z for z in ts]
                        if not all(z.k == 'bin' and z.op == '==' and (z.c[1].k == 'num' or z.c[1].k == 'id' and id(z.c[1]) not in s.bind) and s.S(z.c[1]) not in ('true', 'false', 'NULL') and X in (None, s.S(z.c[0])) and s.ty(z.c[0]) not in ('float', 'double', 'bool') and s.ty(z.c[0])[-1:] != '*' for z in ts) or len({s.S(z.c[0]) for z in ts}) > 1:
                            if rows: rows.append((None, q))
                            break
                        X = s.S(ts[0].c[0]); x = ts[0].c[0]; rows.append(([s.S(z.c[1]) for z in ts], q.c[1])); q = q.c[2] if len(q.c) > 2 else None
                    if len(rows) > 1 and rows[0][0] and s.pure(x) and not any(z.k == 'break' for _, y in rows for z in y.walk()) and len(rows) <= 9 and not any(s.hasdecl(y) for _, y in rows):
                        yield 'switch', [(n.a, n.b, f'switch ({s.T(x)}) {{\n' + ''.join((''.join(f'{i}case {l}:\n' for l in lab) if lab else f'{i}default:\n') + ''.join(f'{i}\t{s.re(z, i)}\n' for z in s.stmts(y)) + ('' if s.ends(y) else f'{i}\tbreak;\n') for lab, y in rows) + i + '}')]

    # ---- one variable for two, two for one
    def locals2(s):
        loops = [n for n in s.tree.walk() if n.k in ('for', 'while', 'do')]; info = {}
        for v in s.vars:
            if v.item is None or v.arr or '&' in v.ptr or not v.uses or v.no in s.exposed and v.ty not in VEC or re.search(r'\bstatic\b', v.decl.op): continue
            a, b = min(u.a for u in v.uses), max(u.b for u in v.uses); a = min(a, v.item.a) if v.item.c else a
            for n in loops:
                if a < n.a < b < n.b or n.a <= a and b <= n.b and not (n.a <= v.decl.a < n.b) and False: b = n.b
                if n.a < a < n.b < b: a = n.a
            info[v.no] = v, a, b
        L = sorted(info.values(), key=lambda q: q[1])
        for x, (v, a, b) in enumerate(L):
            for w, c, d in L[x + 1:]:
                if v.ty == w.ty and v.ty not in VEC and v.ptr == w.ptr and b <= min(c, s.stmt(min(w.uses, key=lambda q: q.a))[0].a) and v.name != w.name and v.item.x[0] == w.item.x[0]:
                    lp = [n for n in loops if n.a <= a and d <= n.b]
                    if any(not (n.a <= v.decl.a < n.b) for n in lp) and not (s.fresh(v, s.stmt(min(v.uses, key=lambda q: q.a))[0]) and s.fresh(w, s.stmt(min(w.uses, key=lambda q: q.a))[0])): continue
                    if not (v.home is w.home or any(z is v.home for z in s.ups(w.home))): continue
                    if w.item.c:
                        if len(w.decl.c) > 1 or w.item.x[2] != '=' or w.item.c[0].k == 'init' or w.decl.up.k != 'block' and w.decl.up.k != 'for': continue
                        gone = [(w.decl.a, w.decl.b, f'{v.name} = {s.T(w.item.c[0])}' + ';' * (w.decl.up.k == 'block'))]
                    elif s.fresh(w, s.stmt(min(w.uses, key=lambda q: q.a))[0]) or w.ty in VEC: gone = s.drop(w)
                    else: continue
                    yield 'share', gone + [(u.a, u.b, v.name) for u in w.uses]
        for v, a, b in L:                                                # a later complete store starts a variable of its own
            for u in v.uses[1:]:
                p = u.up
                if p.k != 'assign' or p.op != '=' or p.c[0] is not u or any(p.a <= z.a < p.b for z in v.uses if z is not u) or v.ptr.count('&'): continue
                st = p.up; bl = st.up if st is not None else None
                if st is None or st.k not in ('expr', 'for') or bl is None or bl.k != 'block': continue
                later = [z for z in v.uses if z.a >= u.a]
                if any(z.a > bl.b for z in later) or not [z for z in v.uses if z.a < u.a]: continue
                lp = [n for n in loops if n.a <= u.a < n.b and n is not st]
                if any(any(n.a <= z.a < u.a for z in v.uses) for n in lp): continue
                n = s.new(v.name); rep = [(z.a, z.b, n) for z in later if z is not u]; d = f'{norm(re.sub("const", "", v.decl.op) if not v.ptr else v.decl.op)} {v.ptr}{n}'
                yield 'own', [(st.a, st.a, f'{d};\n{s.ind(st)}'), (u.a, u.b, n), *rep]
                if st.k == 'expr': yield 'own', [(u.a, u.b, d), *rep]
    def ups(s, n):
        while n is not None: yield n; n = n.up


def fl_(t): return t in ('float', 'double') or t in VEC


def self_order(s, c, lo, hi, order):
    """parts that put statements lo..hi of a list into another order; what is between them stays"""
    out = []
    for at, q in zip(range(lo, hi + 1), order):
        if at != q: out.append((c[at].a, c[at].b, s.re(c[q], s.ind(c[at]), 0)))
    return out


def put(t, parts):
    for a, b, n in sorted(parts, key=lambda p: (p[0], p[1]), reverse=True): t = t[:a] + n + t[b:]
    return t


def knowledge(heads):
    """from the headers: names of types, functions with a body of one return (getter), of one store (setter)"""
    K = dict(types=set(), get={}, set={}, mem=collections.defaultdict(list), put=collections.defaultdict(list), one={}, call=set(), far=collections.defaultdict(list), little=set())
    for h in heads:
        h = re.sub(r'/\*.*?\*/|//[^\n]*', '', h, flags=re.S)
        K['types'].update(re.findall(r'\b(?:class|struct|union|enum)\s+(?:\w+_API\s+)?(\w+)', h)); K['types'].update(re.findall(r'\btypedef\b[^;{}]*?\b(\w+)\s*;', h)); K['types'].update(re.findall(r'\}\s*(\w+)\s*;', h)); K['types'].update(re.findall(r'\btypedef\b[^;]*?\(\s*\w*\s*\*\s*(\w+)\s*\)', h))
        K['little'].update(re.findall(r'(?m)^[ \t]*#[ \t]*define\s+LITTLE_(\w+)\(', h))
        for g, m in re.findall(r'\b(\w+)\s*\(\s*(?:void)?\s*\)\s*(?:const)?\s*\{\s*return\s+(\w+->\w+)\s*;\s*\}', h):
            if g not in K['far'][m] and not m.startswith('this'): K['far'][m].append(g)
        for g, m in re.findall(r'\b(\w+)\s*\(\s*(?:void)?\s*\)\s*(?:const)?\s*\{\s*return\s+([A-Za-z_][\w.]*)\s*;\s*\}', h):
            if m in ('true', 'false', 'this', 'NULL'): continue
            K['one'][g] = g not in K['get'] or K['get'][g] == m; K['get'][g] = m
            if g not in K['mem'][m]: K['mem'][m].append(g)
        for g, a, m, z in re.findall(r'\b(\w+)\s*\([^(),]*?\b(\w+)\s*\)\s*\{\s*([A-Za-z_][\w.]*)\s*=\s*(\w+)\s*;\s*\}', h):
            if a == z and g != 'operator': K['set'][g] = m; K['put'][m].append(g)
    K['types'] |= {'DWORD', 'WORD', 'BYTE', 'HANDLE', 'HWND', 'BOOL', 'UINT', 'LONG', 'HRESULT', 'LPSTR', 'LPCSTR', 'FILE', 'size_t', 'time_t', 'WPARAM', 'LPARAM', 'HINSTANCE', 'WIN32_FIND_DATA', 'RECT', 'POINT', 'MSG'}; return K


# ---- the search

PRIOR = dict(move=3, move2=1, split=2, join=2, sink=1, hoist=.7, temp=1.5, temp1=.6, ref=1, inline=2, inline1=2, swap=2, mirror=1.5, order=1.5, group=1, compound=2, steps=1.5, ternary=2, nest=1, early=2, elseless=.7, loop=2, guard=1, type=2, vector=2, test=.5, literal=1, paren=1.5, cast=1, accessor=1, both=1, tail=1.5, tail2=.6)
PRIOR['share'] = .3; PRIOR['getter'] = 6; PRIOR['clock'] = .15; PRIOR['bytes'] = 1.5; PRIOR['orders'] = .3; PRIOR['return'] = 2; PRIOR['else'] = 2


FLOW = {'move', 'move2', 'orders', 'temp', 'temp1', 'ref', 'inline', 'inline1', 'share', 'own', 'sink', 'hoist', 'join', 'split', 'result', 'walk'}


class Search:
    def __init__(s, T, ex, jobs, seconds, seed=1):
        s.T, s.ex, s.jobs, s.end, s.t0, s.rng = T, ex, max(1, jobs), time.time() + seconds, time.time(), random.Random(seed); s.know = knowledge([*T.heads, T.text]); s.types = {}; s.seen = {}; s.keys = {}; s.nodes = []; s.n = 0; s.bad = 0
        s.know['far'] = {e: g for e, g in s.know['far'].items() if e in T.start}
        s.gain, s.dull = {}, collections.Counter(); s.tried, s.good = collections.Counter(), collections.Counter()
    def probe(s, text):
        """types of all expressions, read from the messages of the compiler: struct q_t cannot be initialised with any of them"""
        try: B = Edits(text, s.types, s.know)
        except (ValueError, IndexError): return
        want = {}
        for n in B.tree.walk():
            if n.k in ('bin', 'field', 'index', 'call', 'un', 'cond', 'id', 'cast', 'paren') and not (n.k == 'bin' and n.op == ',') and not (n.k == 'un' and n.op == 'delete') and B.S(n) not in s.types and B.S(n) not in want and id(n) not in B.bind and '//' not in B.T(n):
                if n.up is not None and (n.up.k == 'call' and n.up.c[0] is n): continue
                a, b = B.stmt(n)
                if b is not None and a.k != 'label': want[B.S(n)] = a.a
        rows = list(want.items()); texts, part = [], []
        for i in range(0, len(rows), 90):
            part.append(rows[i:i + 90]); texts.append('struct q_t { int q; };\n' + put(text, [(at, at, f'\n#line {j + 1} "q"\n{{ q_t q_ = ({x}); }}\n#line 5000 "r"\n') for j, (x, at) in enumerate(part[-1])]))
        if not texts: return
        for p, (_, log) in zip(part, compile_many(context(s.T.ctx), texts, ['-Zs'])):
            for l, t in re.findall(r"(?m)^q\((\d+)\) : error C2440: 'initializing' : cannot convert from '(.*?)' to 'struct q_t'", log):
                if int(l) <= len(p): s.types[p[int(l) - 1][0]] = clean(t)

    def edits(s, text):
        """[(weight key, kind, new text, signature)] best first"""
        try: E = Edits(text, s.types, s.know).all()
        except (ValueError, IndexError, RecursionError): return []
        out = []
        for new, (kind, parts) in E.items():
            if new in s.seen: continue
            sig = kind, tuple((norm(text[a:b]), norm(n)) for a, b, n in parts); w = PRIOR.get(kind, 1) * (s.good[kind] + 2) / (s.tried[kind] + 40) * 20
            if s.dull[sig]: w *= .12 ** min(s.dull[sig], 6)
            out.append((s.rng.expovariate(1) / w - (1e6 + s.gain[sig] if sig in s.gain else 0), kind, new, sig))
        out.sort(key=lambda q: -q[0]); return out                     # taken from the end
    def add(s, text, r, parent, kind):
        n = dict(text=text, r=r, up=parent, kind=kind, todo=None, w=r['score'], cold=0); s.nodes.append(n); return n
    def pick(s):
        """a text whose edits are tried next"""
        live = [n for n in s.nodes if n['todo'] is None or n['todo']]
        if not live: return None
        live.sort(key=lambda n: n['w'] + n['cold'] * .004); return live[0] if s.rng.random() < .7 else live[min(int(s.rng.expovariate(.12)), len(live) - 1)]
    def batch(s, size):
        n = s.pick()
        if n is None: return None, []
        if n['todo'] is None: n['todo'] = s.edits(n['text'])
        out = []
        while n['todo'] and len(out) < size:
            q = n['todo'].pop()
            if q[2] not in s.seen: s.seen[q[2]] = None; out.append(q)
        n['cold'] += len(out); return n, out
    def climb(s, limit=None):
        """improves until equal, out of time or out of edits"""
        from concurrent.futures import wait, FIRST_COMPLETED
        fly = {}
        while True:
            while len(fly) < s.jobs + 1 and time.time() < s.end:
                n, b = s.batch(s.T.step)
                if n is None: break
                if b: fly[s.ex.submit(work, s.T.ctx, [q[2] for q in b])] = n, b
            if not fly: return s.best
            for f in wait(fly, return_when=FIRST_COMPLETED)[0]:
                n, b = fly.pop(f)
                for (_, kind, text, sig), r in zip(b, f.result()):
                    s.n += 1; s.seen[text] = r; s.tried[kind] += 1
                    if r is None or r['warn'] > s.start['warn']: s.bad += r is None; s.dull[sig] += 2; continue
                    if r['key'] == n['r']['key']:
                        s.dull[sig] += 1
                        if s.rng.random() < .06: s.add(text, r, n, kind)['w'] += 2
                        continue
                    if r['score'] < n['r']['score']: s.gain[sig] = max(s.gain.get(sig, 0), n['r']['score'] - r['score']); s.good[kind] += 1
                    if r['key'] in s.keys: continue
                    s.keys[r['key']] = text; m = s.add(text, r, n, kind)
                    if r['score'] < s.best['r']['score']:
                        s.best = m
                        if s.best['r']['score'] and len(text) < 20000: s.probe(text)
                if s.best['r']['equal']:
                    for g in fly: g.cancel()
                    wait(fly); return s.best
            if time.time() > s.end + 1:
                for g in fly: g.cancel()
                wait(fly); return s.best

    def evolve(s):
        """a population of sets of edits of one text: two sets are united where they touch different places, an edit is added, dropped or exchanged; then the best text becomes the base"""
        from concurrent.futures import wait, FIRST_COMPLETED
        rng = s.rng; base = s.best
        while time.time() < s.end and not s.best['r']['equal']:
            try: E = [(k, p, x) for x, (k, p) in Edits(base['text'], s.types, s.know).all().items()]
            except (ValueError, IndexError, RecursionError): return s.best
            if not E: return s.best
            rng.shuffle(E); hull = [(p[0][0], p[-1][1]) for _, p, _ in E]; zero = base['r']['score']; w = [.15] * len(E); pop = {base['r']['key']: (zero, frozenset())}; fly = {}; first = list(range(len(E))); idle = 0; best = zero; memo = {}
            def fits(i, j):
                """may both edits be applied? different places; two edits that move or name values also need separate ranges"""
                k = (i, j) if i < j else (j, i)
                if k not in memo:
                    p, q = E[i][1], E[j][1]; ok = all(x[1] <= y[0] and x != y or y[1] <= x[0] for x in p for y in q) and not any(x[0] == y[0] == x[1] == y[1] for x in p for y in q)
                    memo[k] = ok and (E[i][0] not in FLOW or E[j][0] not in FLOW or hull[i][1] <= hull[j][0] or hull[j][1] <= hull[i][0])
                return memo[k]
            def child():
                P = ranked; get = lambda: P[min(int(rng.expovariate(1 / 8)), len(P) - 1)][1]; a = set(get()); u = rng.random()
                if u < .45 and len(P) > 2:
                    for i in rng.sample(list(b := get()), len(b)):
                        if i not in a and all(fits(i, j) for j in a): a.add(i)
                elif u < .6 and a: a.discard(rng.choice(sorted(a)))
                if u >= .6 or rng.random() < .3 or len(a) < 2:
                    for i in rng.choices(range(len(E)), w, k=rng.choice((1, 1, 2))):
                        if i not in a and all(fits(i, j) for j in a): a.add(i)
                return frozenset(a)
            while True:
                ranked = sorted(pop.values(), key=lambda q: q[0])[:60]
                while len(fly) < s.jobs + 1 and time.time() < s.end and idle < max(1500, 4 * len(E)):
                    b = {}
                    while first and len(b) < s.T.step:
                        i = first.pop(); r = s.seen.get(E[i][2], 0)
                        if r == 0: b[E[i][2]] = frozenset([i])
                        elif r and r['key'] != base['r']['key']: w[i] = math.exp((zero - r['score']) / 8) + .05; pop.setdefault(r['key'], (r['score'], frozenset([i])))
                    for _ in range(4 * s.T.step):
                        if len(b) >= s.T.step or first: break
                        c = child()
                        if len(c) > 1 and (x := put(base['text'], [q for i in c for q in E[i][1]])) not in s.seen: b[x] = c
                    if not b: idle += 200; break
                    for x in b: s.seen[x] = None
                    fly[s.ex.submit(work, s.T.ctx, list(b))] = b
                if not fly:
                    if first and time.time() < s.end and idle < max(1500, 4 * len(E)): continue
                    break
                for f in wait(fly, return_when=FIRST_COMPLETED)[0]:
                    b = fly.pop(f)
                    for (x, c), r in zip(b.items(), f.result()):
                        s.n += 1; idle += 1; s.seen[x] = r
                        if r is None or r['warn'] > s.start['warn']:
                            if len(c) == 1: w[next(iter(c))] = 0.
                            continue
                        if len(c) == 1 and r['key'] != base['r']['key']: w[next(iter(c))] = math.exp((zero - r['score']) / 8) + .05
                        s.keys.setdefault(r['key'], x); have = pop.get(r['key'])
                        if have is None or len(c) < len(have[1]): pop[r['key']] = r['score'], c
                        if r['score'] < best: best = r['score']; idle = 0
                        if r['score'] < s.best['r']['score']: s.best = dict(text=x, r=r, up=base, kind=' '.join(E[i][0] for i in c), todo=None, w=r['score'], cold=0); s.nodes.append(s.best)
                if s.best['r']['equal'] or time.time() > s.end + 1:
                    for f in fly: f.cancel()
                    wait(fly); return s.best
            if best < zero: base = s.best; s.probe(base['text'])
            else:                                                      # stuck: go on from another good text
                k = [q for q in sorted(pop.values(), key=lambda q: q[0])[:12] if q[1]]
                if not k: return s.best
                q = rng.choice(k); x = put(base['text'], [z for i in q[1] for z in E[i][1]]) if rng.random() < .8 else s.T.start; base = dict(text=x, r=s.seen.get(x) or s.keys_of(x), up=base if x != s.T.start else None, kind=' '.join(E[i][0] for i in q[1]), todo=None, w=0, cold=0)
        return s.best

    def getters(s):
        """keeps the getters that the class of the function has"""
        t = s.T.start; k = s.know; todo = [(e, g, t.replace(e, g + '()')) for e, gs in k['far'].items() if e in t for g in gs]; k['far'] = {}
        if todo:
            for (e, g, _), (_, log) in zip(todo, compile_many(context(s.T.ctx), [x for _, _, x in todo], ['-Zs'])):
                if 'error' not in log: k['far'].setdefault(e, []).append(g)

    def begin(s):
        s.probe(s.T.start); s.getters(); r = s.T.real; s.start = {**r, 'warn': work(s.T.ctx, [s.T.start])[0]['warn']}; s.best = s.add(s.T.start, s.start, None, ''); s.seen[s.T.start] = s.start; s.keys[r['key']] = s.T.start
    def solve(s, mode):
        s.begin(); end = s.end
        if s.best['r']['equal'] or mode == 'climb': return s.climb() if not s.best['r']['equal'] else s.best
        if mode == 'evolve': return s.evolve()
        s.end = min(end, time.time() + (end - time.time()) * .4); s.climb(); s.end = end; return s.best if s.best['r']['equal'] else s.evolve()

    def many(s, texts):
        texts = list(dict.fromkeys(texts)); parts = [texts[i:i + s.T.step] for i in range(0, len(texts), s.T.step)]; out = {}
        for p, f in [(p, s.ex.submit(work, s.T.ctx, p)) for p in parts]: out.update(zip(p, f.result()))
        s.n += len(texts); return out
    def shrink(s, text, seconds=20):
        """takes back every part of the change that the score does not need"""
        want = s.keys_of(text); end = time.time() + seconds; a0 = s.T.start; ca, cb = s.count(a0), s.count(text)
        def fine(x):
            c = s.count(x); return c is not None and all(v <= max(ca[k], cb[k]) for k, v in c.items()) and all(c[k] >= min(ca[k], cb[k]) for k in ca)
        for cut in (lambda x: x.split('\n'), lambda x: re.findall(r'\w+|\s+|[^\w\s]', x)):
            while time.time() < end:
                a, b = cut(a0), cut(text); glue = '\n' if cut('a b')[0] == 'a b' else ''; ops = []
                for o in difflib.SequenceMatcher(None, a, b, False).get_opcodes():
                    _, i, j, u, v = o
                    if o[0] != 'equal': ops += [(i + k, i + k + 1, u + k, u + k + 1) for k in range(j - i)] if j - i == v - u and glue else [(i, j, u, v)]
                if len(ops) > 60: break
                def back(which):
                    r = list(b)
                    for i, j, u, v in sorted(which, key=lambda o: -o[2]): r[u:v] = a[i:j]
                    return glue.join(r)
                sets = [[o] for o in ops] + [[p, q] for x, p in enumerate(ops) for q in ops[x + 1:]][:150]; tries = {back(w): w for w in sets}; tries = {t: w for t, w in tries.items() if t != text and fine(t)}; got = s.many(list(tries)); ok = [t for t, r in got.items() if r and r['score'] <= want['score'] and r['warn'] <= s.start['warn']]
                if not ok: break
                size = lambda t: sum(max(j - i, v - u) for g, i, j, u, v in difflib.SequenceMatcher(None, cut(a0), cut(t), False).get_opcodes() if g != 'equal'); new = min(ok, key=size)
                if size(new) >= size(text): break
                text = new
        return text
    def prefer(s, text):
        """an inline getter in place of a new variable for the value it returns, if the code stays the same"""
        want = s.keys_of(text)['key']
        for e, gs in s.know['far'].items():
            for m in list(re.finditer(rf'(?m)^[ \t]*(?:const )?(?:float|double) (\w+) = (?:\((?:float|double)\))?{re.escape(e)};\n', text)):
                if re.search(rf'\b{m[1]}\b', s.T.start) or m[0] not in text: continue
                rest = text.replace(m[0], '', 1); T = []
                for g in gs: T += [re.sub(rf'\b{m[1]}\b', f'{g}()', rest), re.sub(rf'\b{m[1]}\b', f'(float){g}()', rest), text.replace(m[0], m[0].replace(e, g + '()'), 1)]
                got = s.many(T); text = next((x for x in T if got[x] and got[x]['key'] == want), text)
        return text
    def keys_of(s, text): return s.many([text])[text]
    def count(s, text):
        try: B = Body(text, s.types, s.know)
        except (ValueError, IndexError): return None
        return collections.Counter(B.S(n) for n in B.tree.walk() if n.k in ('expr', 'return', 'decl', 'raw'))


def run(module, rva, file, name, ex, jobs, minutes, top, seed=1, out=None, mode='climb', before=()):
    """dict of the outcome; the best text is written to a file"""
    t = time.time(); T = Target(module, rva, file, name, top, before=before); S = Search(T, ex, jobs, minutes * 60 - (time.time() - t), seed); b = S.solve(mode); took = time.time() - t; text = b['text']; kinds = []
    while b['up']: kinds.append(b['kind']); b = b['up']
    if text != T.start: text = S.prefer(S.shrink(text))
    r = T.confirm(text) if text != T.start else T.real
    if r is None or r['score'] > T.real['score']: text, r = T.start, T.real
    out = Path(out) if out else ROOT / f'build/x/search_{module}_{rva:x}.cpp'; out.parent.mkdir(parents=True, exist_ok=True); out.write_text(T.file_text(text), encoding='latin1')
    return dict(module=module, rva=f'{rva:#x}', name=T.title, size=match.extents(module)[rva], start=T.real, best=r, kinds=kinds[::-1], n=S.n, bad=S.bad, outputs=len(S.keys), seconds=round(took, 1), how=T.how, out=str(out), diff=diff(T.start, text), note=T.note)


def diff(a, b):
    return [l for l in difflib.unified_diff(a.split('\n'), b.split('\n'), n=0, lineterm='') if l[:3] not in ('---', '+++') and l[:2] != '@@']


def line(r): return f"{r['size']} bytes, {r['diff']} differ, instructions agree {r['agree']:.3f}, score {r['score']}"


def show(R):
    d = R['diff']; print(f"{R['module']} {R['rva']} {R['name']}: original {R['size']} bytes; {R['n']} variants, {R['outputs']} different results, {R['seconds']} s ({R['n'] / max(R['seconds'], .1):.0f}/s), unit: {R['how']}")
    print('start', line(R['start'])); print('best ', line(R['best']) + ('  EQUAL (candidate: tools/lane.py check decides)' if R['best']['equal'] else '' if R['best']['score'] < R['start']['score'] else '  no improvement'))
    if R['note']: print(R['note'])
    if d: print('edits: ' + ' '.join(R['kinds'])); print('\n'.join(x[:200] for x in d[:9])); len(d) > 9 and print(f'... {len(d) - 9} more lines')
    print('text: ' + R['out'])


# ---- many files, tests

def address(p):
    """(module or None, rva or None) from the first comments and the file name"""
    t = '\n'.join(l for l in p.read_text(encoding='latin1').split('\n')[:6] if re.match(r'\s*(//|/\*|\*)', l)); m = re.search(r'\bsrc/(\w+)/', t) or re.search(r'\b(' + '|'.join(pelib.FIRST_PARTY) + r')\b', t + ' ' + p.stem)
    r = re.search(r'0x([0-9a-f]{4,6})\b', t, re.I) or re.search(r'(?:^|_|0x)([0-9a-f]{4,6})$', p.stem) or re.search(r'//\s*([0-9a-f]{4,6})\b', t)
    return m[1] if m and m[1] in pelib.FIRST_PARTY else None, int(r[1], 16) if r else None


def tasks(p, top):
    """[(module, rva, name)] of a near miss file"""
    m, r = address(p); mods = [m] if m else [x for x in ('duke_base', 'prism3d', 'p3shared', *pelib.FIRST_PARTY[3:])]
    if r:
        best = []
        for x in mods:
            if r in match.extents(x):
                try: T = Target(x, r, p, '', top); best.append((-T.real['agree'], x, r, ''))
                except Fail as e: best.append((1, x, r, str(e)))
        if not best: return [(m, r, '!no function of the census at this address')]
        b = min(best); return [(b[1], b[2], '' if b[0] < 1 else '!' + b[3])]
    m = m or 'duke_base'; out = []                                         # a whole class file: every open function with a known address
    try: T = Target.__new__(Target); T.module, T.rva, T.file, T.top, T.sub, T.before = m, 0, p.resolve(), top, '', (); T.input = p.read_text(encoding='latin1').replace('\r\n', '\n'); T.tree = ROOT; T.host(); o = T.full()
    except Fail as e: return [(m, 0, '!' + str(e))]
    have = addresses(m); done = {int(k.split(':')[1], 16) for k in json.loads((ROOT / 'config/accepted.json').read_text()) if k.startswith(m + ':')}; seen = codes(o); it = {title(d[3]) for d in items(T.input) if d[0]}
    for n in seen:
        a = have.get(n)
        if a and a in match.extents(m) and a not in done and plain(n) in it:
            j = judge(o, n, m, a)
            if j and not j['equal'] and j['agree'] > .5: out.append((m, a, n))
    return out or [(m, 0, '!no open function with a known address')]


def many_files(a, ex, top):
    fs = [p for x in a.all for p in (sorted(Path(x).glob('*.cpp')) if Path(x).is_dir() else [Path(x)])]; rows = []; out = open(a.table, 'w') if a.table else None
    def say(x): print(x, flush=True); out and (out.write(x + '\n'), out.flush())
    say(f"{'module':10} {'address':8} {'size':>5} {'start':>8} {'best':>8}  bytes differ      result    variants  file: function, edits")
    for p in fs:
        try: todo = tasks(p, top)
        except Exception as e: todo = [('?', 0, f'!{type(e).__name__} {e}')]
        for m, r, n in todo:
            if n[:1] == '!' or not r: say(f'{m or "?":10} {r or 0:<#8x} {"":5} {"":8} {"":8}  {"":16}  skipped             {p.parent.parent.name}/{p.name}: {n[1:160]}'); continue
            if r in {int(k.split(':')[1], 16) for k in json.loads((ROOT / 'config/accepted.json').read_text()) if k.startswith(m + ':')}: say(f'{m:10} {r:<#8x} {"":5} {"":8} {"":8}  {"":16}  accepted by now     {p.parent.parent.name}/{p.name}'); continue
            try: R = run(m, r, p, n, ex, a.jobs, a.minutes, top, a.seed, None, a.mode)
            except Exception as e: say(f'{m:10} {r:<#8x} {"":5} {"":8} {"":8}  {"":16}  skipped             {p.parent.parent.name}/{p.name}: {type(e).__name__} {str(e)[:160]}'); continue
            s, b = R['start'], R['best']; v = 'EQUAL' if b['equal'] else 'better' if b['score'] < s['score'] - .5 else 'same'; rows.append(v)
            say(f"{m:10} {r:<#8x} {R['size']:5} {s['score']:8} {b['score']:8}  {s['diff']:6} -> {b['diff']:6}  {v:8} {R['n']:9}  {p.parent.parent.name}/{p.name}: {R['name']} {' '.join(R['kinds']) if v != 'same' else ''}")
            if b['equal'] and a.found and not s['equal']: Path(a.found).mkdir(parents=True, exist_ok=True); shutil.copyfile(R['out'], Path(a.found) / f'{m}_{r:x}.cpp')
    say(f"{len(rows)} functions searched: {rows.count('EQUAL')} EQUAL, {rows.count('better')} better, {rows.count('same')} same")


def sample(n, seed, lo=100, hi=800):
    acc = json.loads((ROOT / 'config/accepted.json').read_text()); L = [(k.split(':')[0], int(k.split(':')[1], 16), v) for k, v in acc.items() if lo <= v['size'] <= hi and v['unit'].endswith('.cpp') and '_$E' not in v['name'] and not v['name'].split('|')[-1].startswith('??_')]
    random.Random(seed).shuffle(L); return L


def plant(a, ex, top):
    """damages accepted functions with 1 to 5 edits and searches the way back"""
    rng = random.Random(a.seed); L = sample(0, a.seed); jobs = []
    for m, r, v in L:
        if len(jobs) >= a.plant: break
        try: T = Target(m, r, ROOT / v['unit'], v['name'], top)
        except Fail: continue
        if not T.real['equal']: continue
        S = Search(T, ex, 1, 1); S.probe(T.start); want = a.edits or len(jobs) % 5 + 1; got = None
        for _ in range(60):
            t, ks = T.start, []
            for _ in range(want):
                try: E = Edits(t, S.types, S.know).all()
                except (ValueError, IndexError): break
                by = collections.defaultdict(list)
                for x, (k, _) in E.items(): by[k].append(x)
                if not by: break
                k = rng.choice(sorted(by)); t = rng.choice(by[k]); ks.append(k)
            q = work(T.ctx, [t])[0] if len(ks) == want else None
            if q and not q['equal'] and q['key'] != T.real['key'] and not q['warn']: got = t, ks, q; break
        if got: f = top / f'plant_{m}_{r:x}.cpp'; f.write_text(f"// {v['unit']} {r:#x}\n" + got[0] + '\n', encoding='latin1'); jobs.append((m, r, T.title, f, *got, diff(T.start, got[0])))
    def one(j):
        m, r, n, f = j[:4]; p = subprocess.run([sys.executable, '-I', __file__, m, f'{r:#x}', str(f), '-f', n, '--minutes', str(a.minutes), '--jobs', str(a.jobs), '--mode', a.mode, '-o', str(f.with_suffix('.out'))], capture_output=True, text=True); return p.stdout + p.stderr[-400:]
    t = time.time(); won = 0; by = collections.Counter(); kinds = collections.defaultdict(lambda: [0, 0]); rate = []
    with ThreadPoolExecutor(a.parallel) as tp:
        for j, o in zip(jobs, tp.map(one, jobs)):
            ok = 'EQUAL' in o; won += ok; by[len(j[5]), ok] += 1; z = re.search(r'(\d+) variants.*?([\d.]+) s \((\d+)/s', o)
            for k in j[5]: kinds[k][not ok] += 1
            print(f"{'restored' if ok else 'LOST    '} {j[0]} {j[1]:#x} {j[2]} damaged by {' '.join(j[5])}: score {j[6]['score']}; {z[0] if z else o[-300:]}", flush=True)
            if not ok: b = re.search(r'best .*', o); print('         ' + (b[0] if b else '') + '\n' + '\n'.join('         ' + l for l in j[7][:12]))
    print(f'{won} of {len(jobs)} restored in {time.time() - t:.0f} s; ' + ', '.join(f'{n} edits: {by[n, True]}/{by[n, True] + by[n, False]}' for n in ([a.edits] if a.edits else range(1, 6)))); print('lost by kind: ' + ' '.join(f'{k} {v[1]}/{sum(v)}' for k, v in sorted(kinds.items()) if v[1]))


def prove(a, ex, top):
    how = collections.Counter()
    for m, r, v in sample(0, a.seed)[:a.prove]:
        try: T = Target(m, r, ROOT / v['unit'], v['name'], top); how[T.how] += 1; how['equal to the original'] += T.real['equal']
        except Fail as e: how['failed: ' + str(e)[:40]] += 1
    print('same code as the ordinary build of the whole file (alone: isolated function + precompiled header; unit: whole unit + precompiled header; whole: no precompiled header)'); print(dict(how))


def main():
    import argparse
    from concurrent.futures import ProcessPoolExecutor
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument('args', nargs='*'); p.add_argument('-f', default=''); p.add_argument('-o'); p.add_argument('--minutes', type=float, default=1); p.add_argument('--jobs', type=int, default=8); p.add_argument('--seed', type=int, default=1)
    p.add_argument('--mode', choices=('climb', 'evolve', 'mix'), default='climb', help='mix: 40 %% of the time climbing, then evolution'); p.add_argument('--before', nargs='*', default=(), help='functions of the unit, or near miss .cpp files, that must stand in front of the target'); p.add_argument('--edits', type=int, default=0, help='with --plant: this number of edits in every function'); p.add_argument('--all', nargs='+'); p.add_argument('--table'); p.add_argument('--found'); p.add_argument('--plant', type=int); p.add_argument('--parallel', type=int, default=4); p.add_argument('--prove', type=int); a = p.parse_args(); calm(); top = scratch()
    try:
        with ProcessPoolExecutor(max(1, a.jobs), initializer=calm) as ex:
            if a.all: many_files(a, ex, top)
            elif a.plant: plant(a, ex, top)
            elif a.prove: prove(a, ex, top)
            elif len(a.args) == 3: show(run(a.args[0], int(a.args[1], 16), a.args[2], a.f, ex, a.jobs, a.minutes, top, a.seed, a.o, a.mode, a.before))
            else: print(__doc__); return 2
    except Fail as e: print('ERROR', e); return 2
    except KeyboardInterrupt: return 130
    finally: shutil.rmtree(top, ignore_errors=True)
    return 0


if __name__ == '__main__': sys.exit(main())
