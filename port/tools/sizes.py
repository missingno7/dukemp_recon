"""Sizes of memory that src/ writes as numbers: right with 32 bits, too small when the structure behind the number holds pointers.

  python -I port/tools/sizes.py [-v]      exit code 1 when a line is neither in port/sizes.txt nor gone; -v lists all lines

Three forms are looked at, in every line that allocates, measures or steps through memory: a number of 12 or more, or a hexadecimal one, that is a term of a sum (the head of a block in
front of its tables), a file read or written in one piece of 16 bytes or more, and one read or written by the size of a class or
by a member that holds a size (the file has the structure of the original, with pointers of four bytes: port/include/decal_file.h). A person decides: sizeof when the number is a structure with pointers (in src/ if the bytes stay, else in port/overlay.json), or a line in
port/sizes.txt with the reason why it is right. layouts.py and the compiler cannot see such a number.
"""
import re, sys
from pathlib import Path
sys.path.insert(0, __file__.rsplit('sizes', 1)[0])
import survey
ROOT = survey.ROOT
WORD = re.compile(r'alloc|sizeof|init_mm|ALIGN|memset|memcpy|memmove|vfs_read|vfs_write|\w*(size|bytes|memory|need)\w*\s*[+]?=(?!=)|\b\*?(mem|ptr|mptr|fptr|memory)\s*\+=|return .*sizeof|set_pars', re.I)
N = r'(?:0x[0-9a-f]+|1[2-9]|[2-9]\d|\d{3,})'
SUM = re.compile(rf'(?<![\w.*%/ ]) ?{N}(?: \* \w+)? \+ |[+] {N}(?![\w.])|\+= {N}(?![\w.])|(?:vfs_read|vfs_write|_read|_write)\(.*, (?:0x[0-9a-f]+|1[6-9]|[2-9]\d|\d{{3,}})\)')
FILE = re.compile(r'\bvfs_(?:read|write)\(.*, (?:sizeof\((?!vec\d_t)\w+_[te]\)|\w+_size)\)')
NOT = re.compile(r'evalue_def_t|offsetof|^\s*(#include|//|extern|static cvar_t|\{ ?&)|ET_\w+')


def places():
    fs = dict.fromkeys(u for l in survey.port_units().values() for u in l if u.startswith('src/'))
    for h in sorted((ROOT / 'src').rglob('*.h')): fs[h.relative_to(ROOT).as_posix()] = None
    for f in fs:
        p = ROOT / 'build/run/overlay/files' / f; p = p if p.exists() else ROOT / f
        for n, l in enumerate(p.read_text(encoding='latin1').split('\n'), 1):
            s = re.sub(r'\[[^\[\]]*\]', '[]', re.sub(r'"[^"]*"', '""', l.split('//')[0]))
            if not NOT.search(s) and WORD.search(s) and (SUM.search(s) or FILE.search(s)): yield f, n, ' '.join(l.split('//')[0].split())


def known():
    r, f = {}, ''
    for l in (ROOT / 'port/sizes.txt').read_text(encoding='latin1').splitlines():
        if l.startswith('src/'): f = l.split()[0]
        elif l.startswith('\t'): r[f, ' '.join(l.split())] = False
    return r


def main():
    ok, bad, n = known(), 0, 0
    for f, k, l in places():
        n += 1
        if '-v' in sys.argv: print(f'{f}:{k}: {l}')
        if (f, l) in ok: ok[f, l] = True
        else: bad += 1; print(f'NEW {f}:{k}: {l}')
    for (f, l), seen in ok.items():
        if not seen: bad += 1; print(f'GONE, drop it from port/sizes.txt: {f}: {l}')
    print(f'{n} lines with a size as a number, {bad} not judged'); sys.exit(bool(bad))


if __name__ == '__main__': main()
