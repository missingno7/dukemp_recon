"""Assembly in the source is allowed only where the original had it. config/assembly.json lists every case; the gate checks each one.

An entry names one function in one source file and cites sites in the original: module:address and the size of the core, the part of the
assembly that does not depend on the surrounding code. The checks:
  1. every assembly block of src/ lies inside a listed function; _emit, naked, db and byte data are never allowed, nor is dead code (if (0)) in a function; a disabled check inside a macro (LIST_CHECK) is allowed
  2. all cited sites hold the same original bytes, whole instructions, at least 5 bytes, and the listed function contains the same instructions
  3. outside the core the listed function only moves operands (mov, fld, fst, fstp, push, pop)
  4. the compiler never produces the core: no function of a unit that does not include the listed file contains it
Functions that contain a core are marked `asm` in config/accepted.json and counted on their own line of the README.
"""
import json, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import mod, ROOT

LIST = ROOT / 'config/assembly.json'
DEAD = re.compile(r'^(?!\s*#\s*define)[^\n]*\bif\s*\(\s*(?:0|false)\s*\)', re.M)      # a disabled check in a macro (LIST_CHECK in p3_containers.h) is not meant
NEVER = r'\b_{0,2}emit\b|\bnaked\b|#\s*pragma\s+(?:code_seg|comment)|\b[dD][bBwWdD]\s+\w'
BLOCK = re.compile(r'\b_{0,2}asm\b\s*(\{[^{}]*\}|[^\n{]*)')
MOVES = {'mov', 'fld', 'fst', 'fstp', 'push', 'pop'}


def strip(t): return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"', ' ', t, flags=re.S)


def body(t, name):
    """(start, end) of the one definition of name in stripped text t"""
    m = [m for m in re.finditer(r'(?<![\w:~])' + re.escape(name) + r'\s*\([^;{}]*\)\s*(?:const\s*)?\{', t)]
    if len(m) != 1: return None
    i = m[0].end(); n = 1
    while n and i < len(t): n += {'{': 1, '}': -1}.get(t[i], 0); i += 1
    return m[0].start(), i


def core(e):
    """the original bytes of an entry, or an error text"""
    from odis import MD
    out = set()
    for s in e['sites']:
        k, r = s.split(':'); b = mod(k).read(int(r, 16), e['size']); L = list(MD.disasm(b, 0))
        if not L or sum(i.size for i in L) != e['size']: return f'{s}: not whole instructions'
        out.add(bytes(b))
    if len(out) != 1: return 'the cited sites differ'
    return out.pop() if e['size'] >= 5 else 'core is shorter than 5 bytes'


def words(lines): return [re.sub(r'^\w+:\s*', '', x).split()[0].lower() for x in lines if x.strip()]


def scan(files=None, entries=None):
    """[(file, problem)] of all sources. files: {path text: source text} for tests"""
    from odis import MD
    entries = json.loads(LIST.read_text(encoding='utf-8'))['entries'] if entries is None else entries; out = []; seen = set()
    if files is None: files = {p.relative_to(ROOT).as_posix(): p.read_text(encoding='latin1') for p in sorted((ROOT / 'src').rglob('*')) if p.suffix in ('.cpp', '.c', '.h', '.inl')}
    for p, t in files.items():
        t = strip(t)
        if x := re.search(NEVER, t if p[-4:] != '.asm' else ''):
            if not re.match(r'[dD]', x[0]) or any(x.start() >= b.start() and x.end() <= b.end() for b in BLOCK.finditer(t)): out.append((p, x[0]))
        if DEAD.search(t): out.append((p, 'dead code: if (0)'))
        for e in (e for e in entries if e['file'] == p):
            z = body(t, e['function']); c = core(e); n = f"{p}:{e['function']}"
            if z is None: out.append((n, 'not defined exactly once')); continue
            if isinstance(c, str): out.append((n, c)); continue
            seen.add(n); w = words(re.split(r'[\n;]', ' \n '.join(b[1].strip('{}') for b in BLOCK.finditer(t[z[0]:z[1]])))); k = [i.mnemonic for i in MD.disasm(c, 0)]
            at = [i for i in range(len(w) - len(k) + 1) if w[i:i + len(k)] == k]
            if not at: out.append((n, 'the core is not in the source'))
            elif set(w[:at[0]] + w[at[0] + len(k):]) - MOVES: out.append((n, 'more than operand moves around the core'))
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


def mark(fns, entries=None):
    """set f.asm on every function that contains an approved core; report cores that the compiler makes from C++"""
    entries = json.loads(LIST.read_text(encoding='utf-8'))['entries'] if entries is None else entries; out = []; inc = {}
    for e in entries:
        c = core(e)
        if isinstance(c, str): continue
        for f in fns:
            if c in f.data and not f.unit.endswith('.asm'):
                if f.unit not in inc: inc[f.unit] = closure(f.unit)
                if e['file'] in inc[f.unit]: f.asm = e['function']
                else: out.append((f"{e['file']}:{e['function']}", f'the compiler produces this core from C++ too: {f.unit} {f.name}'))
        if not any(getattr(f, 'asm', '') == e['function'] and f.state == 'STRICT' for f in fns): out.append((f"{e['file']}:{e['function']}", 'no matching function uses it'))
    return out
