"""Second witness: compile a unit with /Od and compare it with p3builder.exe, an unoptimized 2002 build of the same engine sources.
Not an acceptance gate (relocation targets are masked); it checks that the *source* is authentic: statement order, helper calls, locals.

  python -I tools/second.py FILE.cpp [-f SUBSTR] [-v]
"""
import difflib, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, pelib
from coff import Obj
from odis import MD


def main(a):
    m = pelib.Module(pelib.ROOT / 'research/ref/cd_editor/p3builder.exe'); at = {n: r for _, r, n in m.exports if n}
    o = Obj(cc.build(Path(a[0]), ['-Od', '-G6', '-MD', '-GX'])); sub = a[a.index('-f') + 1] if '-f' in a else ''; ok = n = 0
    for y in sorted(o.symbols.values(), key=lambda y: (y.section, y.value)):
        if y.type != 0x20 or y.section <= 0 or y.name not in at or sub not in y.name: continue
        s = o.sections[y.section - 1]; end = min([z.value for z in o.symbols.values() if z.section == y.section and z.type == 0x20 and z.value > y.value] + [len(s.data)])
        p = bytearray(s.data[y.value:end].rstrip(b'\x90\xcc')); q = bytearray(m.read(at[y.name], len(p))); rel = {}
        for r in s.relocs:
            i = r.off - y.value
            if 0 <= i < len(p): p[i:i + 4] = q[i:i + 4] = b'\0' * 4; rel[i] = o.symbols[r.sym].name
        n += 1; ok += p == q; print('SAME ' if p == q else 'DIFF ', hex(at[y.name]), len(p), y.name)
        if '-v' in a and p != q:
            full = bytearray(m.read(at[y.name], len(p) + 400)); A = []
            for i in MD.disasm(bytes(full), 0):
                A.append(f'{i.mnemonic} {i.op_str}')
                if i.mnemonic == 'ret': break
            B = [f'{i.mnemonic} {i.op_str}' + ''.join(' ; ' + rel[k] for k in range(i.address, i.address + i.size) if k in rel) for i in MD.disasm(bytes(p), 0)]
            z = lambda t: re.sub(r'(call|j\w+) .*', r'\1', t.split(' ; ')[0])
            for tag, i, j, k, l in difflib.SequenceMatcher(None, list(map(z, A)), list(map(z, B)), False).get_opcodes():
                for w in range(max(j - i, l - k)): print(f"   {A[i + w] if i + w < j else '':<50.50}{' ' if tag == 'equal' else '|'} {B[k + w] if k + w < l else ''}")
    print(f'same {ok} / {n}')


if __name__ == '__main__': main(sys.argv[1:])
