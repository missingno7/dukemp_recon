"""Offsets of members that src/ writes as numbers in its tables of values (evalue_def_t) -> offsetof(class, member), because the numbers are wrong with 64-bit pointers.

  python -I port/tools/offsets.py      writes port/offsets.json, which tools/overlay.py applies. Run it again when src/ has changed; when src/ has no numbers left, both can go.

The member at an offset comes from the layout that Clang gives the class for 32-bit Windows; check_changes.py proves with Visual C++ 6 that the number stays the same.
"""
import json, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, __file__.rsplit('offsets', 1)[0])
import survey
ROOT = survey.ROOT
RECORD = re.compile(r'^(?:static )?evalue_def_t (\w+)::(\w+)\s*=\s*\{(.*?)\};', re.M | re.S)
NUMBER = re.compile(r'0x(?!f{8})[0-9a-f]+|[1-9]\d*')


def fields(text, cls):
    """[(offset, depth, type, name)] of the class, members of base classes included; base classes themselves are left out"""
    m = re.search(rf'^ +0 \| (?:class|struct) {cls}$\n((?:.*\|.*\n)+?) +\| \[', text, re.M); r = []
    for l in m[1].splitlines():
        m = re.match(r' *(\d+)(?::(\d+)-\d+)? \|( +)(.*)', l)
        if m and ' base)' not in m[4] and 'table pointer' not in m[4]: r.append((int(m[1]) + int(m[2] or 0) // 8, len(m[3]), *m[4].rsplit(' ', 1)))
    return r


def member(fs, off):
    hit = [f for f in fs if f[0] == off]
    if not hit: return None
    hit = [f for f in hit if re.fullmatch(r'\w+', f[3])]  # not the union around it, which has no name
    if not hit: return None
    f = min(hit, key=lambda f: f[1]); path = [f]; i = fs.index(f)
    for g in reversed(fs[:i]):                              # the members that contain it
        if g[1] < path[0][1] and re.match(r'(class|struct|union) ', g[2]): path.insert(0, g)
        elif g[1] < path[0][1]: break
    return '.'.join(g[3] for g in path if re.fullmatch(r'\w+', g[3]))


def one(u):
    t = (ROOT / u).read_text(encoding='latin1').replace('\r\n', '\n'); todo = []
    for m in RECORD.finditer(t):
        a = re.split(r',(?![^()]*\))', m[3])
        if any(NUMBER.fullmatch(x.strip()) for x in a[8:11]) or (a[12].strip() == 'ME_DSTRING' and a[6].strip() == '4'): todo.append((m, a))
    if not todo: return u, [], []
    cmd = [x for x in survey.command('mingw', []) if not x.startswith(('--target', '--sysroot'))]
    cmd = [*cmd, '--target=i686-pc-windows-msvc', '-isystem', 'C:/msys64/mingw64/include', '-D__MSVCRT__', '-Xclang', '-fdump-record-layouts-complete', u]
    text = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, errors='replace').stdout; edits, lost = [], []
    for m, a in todo:
        fs = fields(text, m[1]); b = list(a)
        for i in (8, 9, 10):
            x = a[i].strip()
            if not NUMBER.fullmatch(x): continue
            n = member(fs, int(x, 0))
            if n: b[i] = a[i].replace(x, f'offsetof({m[1]}, {n})')
            else: lost.append(f'{u}: {m[1]}::{m[2]} {x}, before it: {[f for f in fs if f[0] <= int(x, 0)][-1]}')
        if a[12].strip() == 'ME_DSTRING': b[6] = a[6].replace('4', 'sizeof(dstring_t)')
        if b != a: edits.append([m[0], m[0].replace(m[3], ','.join(b))])
    if edits and '<stddef.h>' not in t: edits.append(['#include', '#include <stddef.h>\n#include'])
    return u, edits, lost


def main():
    r, n = {}, 0
    with ThreadPoolExecutor(6) as ex:
        for u, e, lost in ex.map(one, sorted({x for l in survey.units(None, True).values() for x in l})):
            if e: r[u] = e; n += len(e)
            for l in lost: print(l)
    (ROOT / 'port/offsets.json').write_text(json.dumps(r, indent=1), encoding='utf8', newline='\n'); print(f'{n} places in {len(r)} files')


if __name__ == '__main__': main()
