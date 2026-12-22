"""Functions without an accepted match, in address order.

  python -I tools/todo.py MODULE [FROM-TO] [-a]        FROM-TO: RVAs, TO excluded. -a: also what the compiler generates (initialisers, exception handlers, deleting destructors)

Columns: address, size, how it is called, owner, callers, functions it calls that have no match either, file of the nearest accepted function before it,
`like`: a function with the same code apart from addresses, offsets and constants.
this/N = ecx is read before it is written, N = argument words the function removes; cdecl = it removes none. Owner: vtable slot (class, slot number, name if known) or
the name of a binding. All of it is derived from the original by tools/census.py and tools/entities.py; the calling form is a guess for functions without arguments.
"""
import bisect, json, sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import match, odis
from odis import MD
from pelib import FIRST_PARTY, ROOT, mod


def form(m, r, n):
    ecx = None; pop = None
    for i in MD.disasm(m.read(r, n), r):
        if ecx is None:
            rd, wr = i.regs_access(); rd, wr = {i.reg_name(x) for x in rd}, {i.reg_name(x) for x in wr}; same = i.mnemonic in ('xor', 'sub') and i.op_str == 'ecx, ecx'
            if {'ecx', 'cx', 'cl'} & rd and not same and i.mnemonic != 'push' or i.mnemonic == 'push' and i.op_str == 'ecx' and i.address > r + 12: ecx = True
            elif {'ecx', 'cx', 'cl'} & wr or same or i.mnemonic == 'call': ecx = False
        if i.mnemonic == 'ret': pop = i.operands[0].imm // 4 if i.operands else 0; break
    return ('this/' + str(pop or 0)) if ecx else 'cdecl' if not pop else f'std/{pop}'


def main(a):
    key = a[0]; m = mod(key); al = '-a' in a; rg = next((x for x in a[1:] if '-' in x[1:]), None); lo, hi = (int(x, 16) for x in rg.split('-')) if rg else (0, m.size)
    every = json.loads((ROOT / 'config/accepted.json').read_text()); acc = {int(k.split(':')[1], 16): v for k, v in every.items() if k.split(':')[0] == key}
    C, E = match.census()[key], match.extents(key, True); N = odis.names(key); own = defaultdict(list); done = sorted(acc); total = [0, 0]
    for row in json.loads((ROOT / 'db/vtables.json').read_text())['rows']:
        if row['vtable'].startswith(key + ':'):
            for s in row['slots']:
                if len(s) > 1 and isinstance(s[1], str) and s[1].startswith('0x'): own[int(s[1], 16)].append(f"{row['cls']}[{s[0]}]" + (f' {odis.short(s[2])}' if len(s) > 2 and s[2] and s[2][0] == '?' else f' {s[2]}' if len(s) > 2 and s[2] else ''))
    G = match.callers(key); like = {}
    for k in FIRST_PARTY:                                        # same code apart from addresses, offsets and constants
        for q, f in match.census()[k].items():
            if f['kind'] == 'function' and match.extents(k)[q] >= 24: like.setdefault(f.get('nh'), []).append((f'{k}:{q:#x}' in every, k, q))
    for r in sorted(E):
        if not lo <= r < hi or r in acc or not al and C[r]['kind'] != 'function': continue
        total[0] += 1; total[1] += E[r]; i = bisect.bisect_left(done, r); u = acc[done[i - 1]]['unit'].split('/')[-1] if i else ''
        o = own.get(r) or ([odis.short(N[r])] if r in N else []); call = [int(x, 16) for x in C[r].get('callees', [])]; open_ = [f'{x:x}' for x in call if x in E and x not in acc]
        w = sorted((x for x in like.get(C[r].get('nh'), []) if x[1:] != (key, r)), reverse=True); twin = f" | like {'accepted ' if w[0][0] else ''}{w[0][1]}:{w[0][2]:#x}" if w else ''
        print(f"{r:#x} {E[r]:5} {form(m, r, E[r]) if C[r]['kind'] == 'function' else C[r]['kind']:8} {'; '.join(o[:2]) + (f' +{len(o) - 2}' if len(o) > 2 else '') or '-'} | from {','.join(f'{x:x}' for x in sorted(G.get(r, ()))[:4]) or '-'} | open {','.join(open_[:8]) or '-'} | {u}{twin}")
    print(f'{total[0]} functions, {total[1]} bytes'); return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
