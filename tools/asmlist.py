"""Assembly in the source is allowed only where the original had it. config/assembly.json lists every case; the gate checks each one.

An entry names one function in one source file and cites sites in the original: module:address and the size of the core, the part of the
assembly that does not depend on the surrounding code. The checks:
  1. every assembly block of src/ lies inside a listed function; _emit, naked, db and byte data are never allowed, nor is dead code (if (0)) in a function; a disabled check inside a macro (LIST_CHECK) is allowed
  2. all cited sites hold the same original bytes, whole instructions, at least 5 bytes (fewer only with an instruction of SPECIAL), and the listed
     function contains the same instructions. A function with several assembly blocks lists each one under `blocks`, in the order of the source
  3. outside the core the listed function only moves operands (mov, fld, fst, fstp, push, pop)
  4. the compiler never produces the core: its instructions occur in no compiled function outside the approved assembly blocks. Where these blocks are is
     taken from the compiler itself (attribute), occurrence by occurrence; no function, unit or instruction is exempt as a whole
  5. every entry stands on its own evidence: no two cite the same original bytes, and a matching function has the entry's own blocks at a cited address
Functions that contain a core are marked `asm` in config/accepted.json and counted on their own line of the README.
"""
import functools, json, re, sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import mod, ROOT

LIST = ROOT / 'config/assembly.json'
DEAD = re.compile(r'^(?!\s*#\s*define)[^\n]*\bif\s*\(\s*(?:0|false)\s*\)', re.M)      # a disabled check in a macro (LIST_CHECK in p3_containers.h) is not meant
NEVER = r'\b_{0,2}emit\b|\bnaked\b|#\s*pragma\s+(?:code_seg|comment)|\b[dD][bBwWdD]\s+\w'
BLOCK = re.compile(r'\b_{0,2}asm\b\s*(\{[^{}]*\}|[^\n{]*)')
SPECIAL = {'cpuid', 'rdtsc', 'pushfd', 'popfd', 'stmxcsr', 'ldmxcsr', 'xorps', 'xorpd', 'emms', 'lock inc', 'lock dec'}   # the compiler never makes these from C++ operators
MOVES = {'mov', 'fld', 'fst', 'fstp', 'push', 'pop'}


def strip(t): return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"', ' ', t, flags=re.S)


def body(t, name):
    """(start, end) of the one definition of name in stripped text t"""
    m = [m for m in re.finditer(r'(?<![\w:~])' + re.escape(name) + r'\s*\([^;{}()]*\)\s*(?:const\s*)?\{', t)]
    if len(m) != 1: return None
    i = m[0].end(); n = 1
    while n and i < len(t): n += {'{': 1, '}': -1}.get(t[i], 0); i += 1
    return m[0].start(), i


def cores(e):
    """the original bytes of every block of an entry, or an error text"""
    from odis import MD
    got = []
    for x in e.get('blocks', [e]):
        out = set(); special = False
        for s in x['sites']:
            k, r = s.split(':'); b = mod(k).read(int(r, 16), x['size']); L = list(MD.disasm(b, 0))
            if not L or sum(i.size for i in L) != x['size']: return f'{s}: not whole instructions'
            out.add(bytes(b)); special = any(i.mnemonic in SPECIAL for i in L)
        if len(out) != 1: return 'the cited sites differ'
        if x['size'] < 5 and not special: return 'core is shorter than 5 bytes'
        got.append(out.pop())
    return got


def proven(e): c = cores(e); return [] if isinstance(c, str) else [bytes(x) for x in c]


def words(lines): return [' '.join(w.lower().split()[:2 if w.lower().startswith(('lock ', 'rep ', 'repe ', 'repne ')) else 1]) for x in lines if (w := re.sub(r'^\s*\w+:\s*', '', x).strip())]   # a prefix belongs to the instruction, as in capstone


def scan(files=None, entries=None):
    """[(file, problem)] of all sources. files: {path text: source text} for tests"""
    from odis import MD
    entries = json.loads(LIST.read_text(encoding='utf-8'))['entries'] if entries is None else entries; out = []; seen = set()
    if files is None: files = {p.relative_to(ROOT).as_posix(): p.read_text(encoding='latin1') for p in sorted((ROOT / 'src').rglob('*')) if p.suffix in ('.cpp', '.c', '.h', '.inl')}
    claim = sorted((s.split(':')[0], int(s.split(':')[1], 16), b['size'], f"{e['file']}:{e['function']}") for e in entries for b in e.get('blocks', [e]) for s in b['sites'])
    for x, y in zip(claim, claim[1:]):
        if x[0] == y[0] and y[1] < x[1] + x[2]: out += [(x[3], f'cites bytes that {y[3]} cites too: {y[0]}:{y[1]:#x}'), (y[3], f'cites bytes that {x[3]} cites too: {y[0]}:{y[1]:#x}')]
    for p, t in files.items():
        t = strip(t)
        if x := re.search(NEVER, t if p[-4:] != '.asm' else ''):
            if not re.match(r'[dD]', x[0]) or any(x.start() >= b.start() and x.end() <= b.end() for b in BLOCK.finditer(t)): out.append((p, x[0]))
        if DEAD.search(t): out.append((p, 'dead code: if (0)'))
        for e in (e for e in entries if e['file'] == p):
            z = body(t, e['function']); c = cores(e); n = f"{p}:{e['function']}"
            if z is None: out.append((n, 'not defined exactly once')); continue
            if isinstance(c, str): out.append((n, c)); continue
            seen.add(n); w = words(re.split(r'[\n;]', ' \n '.join(b[1].strip('{}') for b in BLOCK.finditer(t[z[0]:z[1]])))); rest, pos = [], 0
            for c1 in c:                                                     # the blocks stand in the source in the order of the entry
                k = [i.mnemonic for i in MD.disasm(c1, 0)]; at = next((i for i in range(pos, len(w) - len(k) + 1) if w[i:i + len(k)] == k), None)
                if at is None: out.append((n, 'the core is not in the source')); break
                rest += w[pos:at]; pos = at + len(k)
            else:
                if set(rest + w[pos:]) - MOVES: out.append((n, 'more than operand moves around the core'))
            t = t[:z[0]] + BLOCK.sub(' ', t[z[0]:z[1]]) + t[z[1]:]
        if x := re.search(r'\b_{0,2}asm\b', t): out.append((p, 'assembly that is not on the approved list'))
    if files and len(files) > 5: out += [(f"{e['file']}:{e['function']}", 'listed but not found') for e in entries if f"{e['file']}:{e['function']}" not in seen and not any(o[0] == f"{e['file']}:{e['function']}" for o in out)]
    return out


def closure(src, memo={}):
    """files a unit includes, by the text of its #include lines"""
    todo, got = [ROOT / src], set()
    while todo:
        p = todo.pop().resolve()
        if p in got or not p.exists(): continue
        got.add(p)
        if p not in memo: memo[p] = re.findall(r'^\s*#\s*include\s*["<]([^">]+)', p.read_text(encoding='latin1'), re.M)
        for i in memo[p]: todo += [p.parent / i, ROOT / 'src' / i, ROOT / 'src/include' / i]
    return {p.relative_to(ROOT.resolve()).as_posix() for p in got if ROOT.resolve() in p.parents}


# ---- where the assembly of the source is in the compiled code
#
# The compiler tells it: a second build of every unit concerned has a marker (test eax, NUMBER; it changes no register) at the start and at the end of each approved block.
# Without the markers it must be the same sequence of instructions as the real build (apart from the padding of loops); then the markers give the exact place of every block, inlined copies included.
# Where the two builds differ nothing is attributed, so whatever stands there counts as the compiler's.

MAGIC = 0x5ac00000


def marked(t, entries, first):
    """source text t with markers around every block of these entries of the file; numbers from first on: MAGIC | number << 1 | end. Lines keep their numbers."""
    s = re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"', lambda m: re.sub(r'[^\n]', ' ', m[0]), t, flags=re.S); put = []      # comments and strings blanked, same length
    for n, e in enumerate(entries, first):
        z = body(s, e['function'])
        if z is None: continue
        for b in BLOCK.finditer(s, z[0], z[1]):
            a, c = f'test eax, {MAGIC | n << 1:#x}', f'test eax, {MAGIC | n << 1 | 1:#x}'
            if b[1][:1] == '{':
                x, y = b.start(1) + 1, b.end(1) - 1; inner = s[x:y]
                put += [(x, f' {a} ' + ('' if not inner.split('\n')[0].strip() else '__asm ')), (y, ('' if not inner.split('\n')[-1].strip() else ' __asm') + f' {c} ')]
            else: put += [(b.start(1), f'{{ {a} __asm '), (b.start(1) + len(b[1].rstrip()), f' __asm {c} }}')]
    for x, w in sorted(put, reverse=True): t = t[:x] + w + t[x:]
    return t


def decode(f):
    """({offset: instruction}, first offset that is not code). Jump tables stand behind the code; they are found by the operands that refer to them."""
    if not hasattr(f, '_code'):
        from odis import MD
        L = {i.address: i for i in MD.disasm(bytes(f.data), 0)}; end = max((a + i.size for a, i in L.items()), default=0)
        own = {q: y.value - f.start for q, y, t in f.relocs if t == 6 and y.section == f.sec and f.start <= y.value < f.start + len(f.data)} if hasattr(f, 'sec') else {}
        for a, i in L.items():
            if i.mnemonic[:1] != 'j' or '[' in i.op_str: end = min([end, *(v for q, v in own.items() if a < q < a + i.size and '[' in i.op_str and v > a)])
        f._code = {a: i for a, i in L.items() if a + i.size <= end}, end
    return f._code


PAD = re.compile(r'nop $|lea (\w+), \[\1( \+ 0)?\]$|mov (\w+), \3$')           # instructions without any effect, with which the compiler moves a loop to an address that 16 divides


def unpadded(L):
    """the instructions in order, without padding: a run of instructions without effect that ends exactly at a multiple of 16"""
    out, run = [], []
    for a in sorted(L):
        i = L[a]
        if PAD.match(f'{i.mnemonic} {i.op_str}'): run.append(i); continue
        if run and a % 16: out += run
        run = []; out.append(i)
    return out + run


def attribute(f, g):
    """[(start, end, number of the entry)] of the assembly blocks in f, from g, the same function built with markers"""
    L = unpadded(decode(f)[0]); out, stack, k = [], [], 0
    for i in unpadded(decode(g)[0]):
        if i.mnemonic == 'test' and i.operands[-1].type == 2 and (v := i.operands[-1].imm & 0xffffffff) >> 16 == MAGIC >> 16:
            n = (v & 0xffff) >> 1; at = L[k].address if k < len(L) else len(f.data)
            if not v & 1: stack.append((n, at))
            elif stack and stack[-1][0] == n: out.append((stack.pop()[1], at, n))
            else: break                                                      # an end without its start
            continue
        if k == len(L): break
        x = L[k]; branch = x.mnemonic[0] == 'j' or x.mnemonic in ('call', 'loop')
        if x.mnemonic != i.mnemonic or (x.op_str != i.op_str and not (branch and '[' not in x.op_str)): break
        k += 1
    return sorted(out)                                                       # a block that is still open here is not attributed


FRAME = re.compile(r'\b(?:ebp|esp)(?: [+-] (?:0x)?[0-9a-f]+)?(?=\])')               # [ebp + 8]: which slot of the stack it is says nothing about who wrote the instruction


def plain(i, start, n):
    """an instruction without its stack slot; the target of a jump counts from the start of the core of n instructions, or as OUT"""
    if i.mnemonic[0] == 'j' and '[' not in i.op_str: t = i.operands[0].imm - start; return i.mnemonic, t if 0 <= t <= n else 'OUT'
    return i.mnemonic, FRAME.sub('FRAME', i.op_str)


@functools.lru_cache(None)
def shape(core):
    """(plain instructions of a core, pattern of bytes that every function with these instructions contains: a quick test before anything is decoded)"""
    from odis import MD
    L = list(MD.disasm(core, 0)); r = b''
    for i in L: r += re.escape(bytes(i.bytes)) if i.mnemonic[0] != 'j' and not FRAME.search(i.op_str) else rb'[\s\S]?' + re.escape(bytes(x for x in i.opcode if x)) + rb'[\s\S]{1,10}?'
    return [plain(i, 0, len(core)) for i in L], re.compile(r)


def places(f, core):
    """[(start, end)] of the core in f: the same whole instructions, in any stack slot. Not a search for bytes: those also occur inside other instructions
    (xorps 0f57c0 inside xorpd 660f57c0) and in numbers. Behind the decoded code (jump tables) bytes count too, because nobody can tell there."""
    g, quick = shape(core); out = []
    if core not in f.data and not quick.search(f.data): return out
    L, end = decode(f); o = sorted(L); n = len(core)
    for k, a in enumerate(o[:len(o) - len(g) + 1]):
        if L[a].mnemonic == g[0][0] and all(plain(L[x], a, n) == y for x, y in zip(o[k:k + len(g)], g)): z = L[o[k + len(g) - 1]]; out.append((a, z.address + z.size))
    p = f.data.find(core, max(0, end - n + 1))
    while p >= 0:
        if (p, p + n) not in out: out.append((p, p + n))
        p = f.data.find(core, p + 1)
    return out


def spans(fns, units, entries, good):
    """{id(function): blocks} for every function that holds a core and is in a unit that includes an approved file"""
    import cc, match, shutil, tempfile; from coff import Obj; from concurrent.futures import ThreadPoolExecutor
    C = [c for e in entries for c in proven(e)]; hold = [f for f in fns if not f.unit.endswith('.asm') and any(places(f, c) for c in C)]; need = {f.unit for f in hold}
    files = {entries[n]['file'] for n in good}; todo = [u for u in units if u['src'] in need and closure(u['src']) & files]
    if not todo: return {}
    (ROOT / 'build/tmp').mkdir(parents=True, exist_ok=True); d = Path(tempfile.mkdtemp(dir=ROOT / 'build/tmp'))
    try:
        shutil.copytree(ROOT / 'src', d / 'src')
        for p in files:
            t = (ROOT / p).read_text(encoding='latin1')
            for n in good:
                if entries[n]['file'] == p: t = marked(t, [entries[n]], n)
            (d / p).write_text(t, encoding='latin1', newline='')
        def one(u): return u, Obj(cc.build(d / u['src'], match.PROFILES[u.get('profile', 'dll')] + u.get('flags', []), include=(d / 'src', d / 'src/include')))
        with ThreadPoolExecutor(6) as ex: G = {(u['module'], g.unit, g.name): g for u, o in ex.map(one, todo) for g in match.functions(o, u['module'], u['src'])}
    finally: shutil.rmtree(d, ignore_errors=True)
    return {id(f): attribute(f, g) for f in hold if (g := G.get((f.module, f.unit, f.name)))}


def judge(fns, entries, S, good, asm=frozenset()):
    """rule 4 and the use of every entry. S: blocks of every function; good: numbers of the entries that passed the checks 1 to 3 on their own evidence; asm: names of
    functions of assembler files that tools/nasm.py has rejected. An occurrence of a core is excused only if it lies completely inside one block of a good entry, or in a function
    of a proven assembler file. An entry that fails here excuses nothing: repeated until nothing changes, so neither the order of the list nor two entries that name each other matter."""
    out = []; hits = []; used = set()
    for n, e in enumerate(entries):
        for c in sorted(set(proven(e))):
            for f in fns:
                for p, q in places(f, c): hits.append((n, f, p, None if f.unit.endswith('.asm') and f'{f.unit}:{f.name}' not in asm else {k for a, b, k in S.get(id(f), ()) if a <= p and q <= b}))
    fail = {}; live = set(good)
    while True:
        new = {}
        for n, f, p, by in hits:
            if by is None or by & live: continue
            new.setdefault(n, f'the compiler produces this core from C++ too: {f.unit} {f.name} +{p:#x}' + (' (inside the assembly of an entry that is itself rejected)' if by else ''))
        gone = live & set(new); fail = {**new, **fail}; live -= gone
        if not gone: break
    place = defaultdict(set)
    for f in fns:
        for n in sorted({k for _, _, k in S.get(id(f), ())} & live):
            own = [(a, b) for a, b, k in S[id(f)] if k == n]; at = [[p for p, q in places(f, c) if f.data[p:q] == c and any(a <= p and q <= b for a, b in own)] for c in proven(entries[n])]
            if at and all(at):                                               # every block, with the very bytes of the original
                f.asm = entries[n]['function']
                if f.state == 'STRICT': used.add(n); [place[n, k].add(f'{f.module}:{f.rva + p:#x}') for k, x in enumerate(at) for p in x]
    for n, e in enumerate(entries):
        k = f"{e['file']}:{e['function']}"
        if n in fail: out.append((k, fail[n]))
        if n not in used: out.append((k, 'no matching function uses it'))
        elif any(not place[n, i] & set(b['sites']) for i, b in enumerate(e.get('blocks', [e]))): out.append((k, 'its assembly stands at other addresses than the cited ones'))
    return out


def mark(fns, entries=None, units=(), asm=frozenset()):
    """set f.asm on every function that contains an approved core inside its own block; report cores that the compiler makes from C++"""
    entries = json.loads(LIST.read_text(encoding='utf-8'))['entries'] if entries is None else entries
    bad = {x[0] for x in scan(None, entries)} if units else set(); good = [n for n, e in enumerate(entries) if e['file'] not in bad and f"{e['file']}:{e['function']}" not in bad]
    return judge(fns, entries, spans(fns, units, entries, good) if units else {}, good, asm)
