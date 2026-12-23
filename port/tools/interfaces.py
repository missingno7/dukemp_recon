"""Do both sides of the interface between the modules agree?  The host exports a function, a plugin calls it through a pointer that it declares itself (P3_IF, vexgen/*.cpp).
In the original only the bytes on the stack and st(0) count, so a wrong type does no harm there. With a 64-bit compiler it does: float against double, int against pointer.

  python -I port/tools/interfaces.py [-v]      exit code 1 when a difference changes how the value travels; -v also shows harmless ones
"""
import collections, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, __file__.rsplit('interfaces', 1)[0])
import survey
LINE = re.compile(r"^[|` ]*-(VarDecl|FunctionDecl) \S+ (?:prev \S+ )?(?:parent \S+ )?<[^>]*(?:<[^>]*>[^>]*)?> \S+ (?:(?:used|referenced|invalid|implicit) )*(\w+) '([^']*)'(?::'([^']*)')?")


KNOWN = {'client_create': 'wm.cpp passes 0 and a pointer that client.cpp does not use',
 **{'skmod_' + n: 'a number (skmod.cpp) that duke_base keeps as a pointer; only the lower half is used' for n in ('add_pose_animation anim_finished anim_priority close_pose copy_pose_bones get_anim_parm release_anim remove_anim '
    'rmv_pose_animation set_anim_parm set_pose_bone_name set_pose_rotation add_animation open_pose').split()}}


def scan(u):
    p = subprocess.Popen([*survey.command('android', []), '-Xclang', '-ast-dump', '-fno-color-diagnostics', u], cwd=survey.ROOT, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, errors='replace'); out = set(); depth_c = None; body = None
    for l in p.stdout:
        d = len(l) - len(l.lstrip('|` -')) if l else 0
        if d > 4: continue                                                       # declarations of the file and of an extern "C" block
        m = LINE.match(l)
        if m: out.add((m[1], m[2], (m[4] or m[3]).replace(' __attribute__((cdecl))', ''), u))
    p.wait(); return out


def split(t):
    """'ret (args)' or 'ret (*)(args)' -> ret, [args]"""
    i = t.find('(*)(')
    if i >= 0 and t[:i].count('(') == t[:i].count(')') and '(' not in t[:i]: ret, rest = t[:i], t[i + 3:]
    else:
        i = t.find('(')
        if i < 0: return None
        ret, rest = t[:i], t[i:]
    rest = rest[1:rest.rindex(')')]
    a, depth, cur = [], 0, ''
    for ch in rest:
        depth += ch in '(<'; depth -= ch in ')>'
        if ch == ',' and not depth: a.append(cur.strip()); cur = ''
        else: cur += ch
    if cur.strip() and cur.strip() != 'void': a.append(cur.strip())
    return ret.strip(), a


ENUM = re.compile(r'^(const )?(enum )?[a-z_0-9]+$')
def kind(t):
    t = re.sub(r'\b(const|struct|class|enum)\b ?', '', t).strip()
    if t.endswith(('*', '&', 'const')) or '(*' in t: return 'pointer'
    return {'float': 'float', 'double': 'double', 'void': 'void', 'bool': 'bool', 'char': 'int8', 'unsigned char': 'int8', 'signed char': 'int8', 'short': 'int16', 'unsigned short': 'int16', 'long long': 'int64', 'unsigned long long': 'int64',
            'uchar_or_bool': 'int8', 'lcl_func_t': 'pointer', 'entity_factory_t': 'pointer',  # typedefs that clang leaves in place
            'int': 'int', 'unsigned int': 'int', 'ptrdiff_t': 'pointer', '...': '...'}.get(t, 'int' if ENUM.match(t) else t)


def clash(p, f):
    """what the pointer p says against the function f: list of differences that matter, list of the others"""
    (pr, pa), (fr, fa) = split(p), split(f); hard, soft = [], []
    k, q = kind(pr), kind(fr)
    if k != q and k != 'void':
        out = (soft if k in ('int8', 'bool') and q in ('int8', 'bool', 'int') else hard)  # the caller reads the low byte, as in the original
        out.append(f'returns {fr}, taken as {pr}')
    if '...' not in pa and '...' not in fa and len(pa) != len(fa): (hard if len(pa) < len(fa) else soft).append(f'{len(fa)} arguments, called with {len(pa)}')
    for i, (a, b) in enumerate(zip(pa, fa)):
        a, b = kind(a), kind(b)
        if a != b: (soft if {a, b} <= {'int', 'bool', 'int8', 'int16'} else hard).append(f'argument {i + 1} is {fa[i]}, passed as {pa[i]}')
    return hard, soft


def main():
    ptr, fn = collections.defaultdict(lambda: collections.defaultdict(set)), collections.defaultdict(dict); us = [x for l in survey.units(None, True).values() for x in l]
    with ThreadPoolExecutor(6) as ex:
        for s in ex.map(scan, us):
            for k, n, t, u in s:
                if k == 'VarDecl' and '(*' in t: ptr[n][t].add(u)
                elif k == 'FunctionDecl': fn[n].setdefault(t, u)
    bad = 0
    for n in sorted(ptr):
        for p, where in ptr[n].items():
            if n not in fn or not split(p) or re.sub(r'\s', '', p) == 'void(*)()': continue   # nobody can pass anything to it: never called so
            r = [(clash(p, f), f) for f in fn[n] if split(f)]
            if not r or any(not h and not s for (h, s), _ in r): continue
            (h, s), f = min(r, key=lambda x: (len(x[0][0]), len(x[0][1])))
            h = [x for x in h if n not in KNOWN or x.startswith('returns')]
            if h: bad += 1; print(f'{n}: ' + '; '.join(h) + f'   [{len(where)} units, first {min(where)}; {fn[n][f]}]')
            elif '-v' in sys.argv: print(f'   harmless {n}: ' + '; '.join(s))
    print(f'{len(us)} units, {sum(n in fn for n in ptr)} functions seen from both sides, {bad} differences that matter'); sys.exit(bool(bad))


if __name__ == '__main__': main()
