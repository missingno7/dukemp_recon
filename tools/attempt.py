"""Compare one function with the original, instruction by instruction (diagnostic; only tools/verify.py and tools/lane.py decide what counts).

  python -I tools/attempt.py MODULE RVA FILE.cpp [FILE2.cpp ...] [-f NAME-SUBSTRING] [-c CONTEXT] [-q] [--exe] [FLAGS]

FILE is any unit, also a class file with many functions; -f picks the function (needed if the file has several). A file with only the function (no #include) is put into its
unit at the place its address asks for: the unit is named in its first comment (src/...) or found by the class. Several files are variants: they are compiled in
parallel and only ranked. Flags default to those of the unit in config/, else -O2 -G6 -MD -GX. Put scratch files next to the unit or give full include names.
"""
import difflib, json, os, re, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, match, odis, pelib
from coff import Obj
from odis import MD


def lines(data, rel):
    """[(comparison key, text)]"""
    z = bytearray(data); tab = [o for o in rel if o + 4 in rel and o + 8 in rel]; out = []
    for o in rel: z[o:o + 4] = bytes(4)
    if tab: z, data = z[:min(tab)], data[:min(tab)]
    for i, q in zip(MD.disasm(bytes(z), 0), MD.disasm(bytes(data), 0)):
        n = [r for o, r in rel.items() if i.address <= o < i.address + i.size]; far = i.op_str.startswith('0x')
        k = i.mnemonic if i.mnemonic[0] == 'j' and far else 'call R' if i.mnemonic == 'call' and far else f'{i.mnemonic} {i.op_str}' + (' R' if n else '')
        out.append((k, f'{i.address:04x} ' + (k if n else f'{q.mnemonic} {q.op_str}').replace('dword ptr ', '') + (f' ; {odis.short(n[0])}' if n else '')))
    return out


def measure(obj, module, rva, sub):
    fs = [f for f in match.functions(obj, module) if sub in f.name]
    if not fs: return f"no function '{sub}'; the file has " + ', '.join(f.name for f in match.functions(obj, module))[:900]
    if len(fs) > 1: fs = [f for f in fs if f.rva == rva] or [f for f in fs if f.name == f'_{sub}' or f.name.startswith(f'?{sub}@')] or fs
    f = fs[0]; size = match.extents(module)[rva]; m = pelib.mod(module); d = f.data; n = len(d)
    while n > size and d[n - 1] in (0x90, 0xcc): n -= 1
    d = d[:n]; raw, edited = match.compiled(module, rva, size); raw = bytes(raw); rel = {q: y.name for q, y, t in f.relocs if q < n}; names = odis.names(module); orel = {}
    at = lambda t: names.get(t, f'{t:#x}')
    for r in m.relocs_in(rva, rva + size): orel[r - rva] = at(m.u32(r) - m.base)
    for i in MD.disasm(raw, 0):
        if i.size == 5 and i.op_str.startswith('0x') and (i.mnemonic == 'call' or i.mnemonic == 'jmp' and not 0 <= i.operands[0].imm < size): orel[i.address + 1] = at((i.operands[0].imm + rva) & 0xffffffff)
        elif not m.relocs:                                      # the EXE has no .reloc: addresses inside the image
            for o in i.operands:
                v = (o.imm if o.type == 2 else o.mem.disp if o.type == 3 else 0) & 0xffffffff
                if m.base + 0x1000 <= v < m.base + m.size and i.mnemonic[0] != 'j':
                    k = i.bytes.rfind(v.to_bytes(4, 'little')); k >= 0 and orel.setdefault(i.address + k, at(v - m.base))
    A, B = lines(raw, orel), lines(d, rel); sm = difflib.SequenceMatcher(None, [x[0] for x in A], [x[0] for x in B], False)
    a, b = bytearray(raw), bytearray(d)
    for q in orel: a[q:q + 4] = bytes(4)
    for q in rel: b[q:q + 4] = bytes(4)
    diff = sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b)); same = sum(x.size for x in sm.get_matching_blocks()) / max(len(A), len(B), 1)
    if 0 < same < 1:                                                 # the same without the offsets of stack slots: tells a wrong slot order from a wrong structure
        X, Y = ([re.sub(r'\[(esp|ebp)(?: [+-] (?!\w*[*])\w+)?\]', r'[\1]', x[0]) for x in L] for L in (A, B))
        masked = sum(x.size for x in difflib.SequenceMatcher(None, X, Y, False).get_matching_blocks()) / max(len(A), len(B), 1)
    else: masked = same
    return dict(name=f.name + (' (bytes before the edit of GOG)' if edited else ''), size=size, ours=n, diff=diff, agree=same, masked=masked, equal=len(a) == len(b) and not diff and set(orel) == set(rel)), sm, A, B


def show(res, ctx=2):
    r, sm, A, B = res; w = lambda s, n: s[:n].ljust(n)
    for tag, i, j, k, l in sm.get_opcodes():
        if tag == 'equal':
            row = [f'     {w(A[i + q][1], 60)}  {B[k + q][1][:80]}' for q in range(j - i)]
            print('\n'.join(row if len(row) <= 2 * ctx + 1 else row[:ctx] + ['     ...'] + row[len(row) - ctx:]))
        else: print('\n'.join(f"  |  {w(A[i + q][1] if i + q < j else '', 60)}  {(B[k + q][1] if k + q < l else '')[:80]}" for q in range(max(j - i, l - k))))


def placed(module, rva, p, sub):
    """a file with only the function: the whole text of its unit with the function at the place its address asks for (ties depend on what stands in front), and that unit"""
    import search as S
    T = S.Target.__new__(S.Target); t = p.read_text(encoding='latin1').replace('\r\n', '\n'); tree = next((q for q in p.parents if (q / 'config').is_dir() and (q / 'src').is_dir() and (q / 'tools').is_dir()), cc.ROOT)
    T.module, T.rva, T.file, T.top, T.sub, T.before, T.little, T.input, T.tree = module, rva, p, None, sub, (), '', t, tree; T.host(); x = T.text; a, b = T.cands[0]
    pos = {S.plain(n): r for n, r in S.addresses(module).items()}; nxt = sorted((pos[S.title(d[3])], d[1]) for d in S.items(x) if d[0] and not a <= d[1] < b and pos.get(S.title(d[3]), 0) > rva)
    if nxt: q = nxt[0][1]; me = x[a:b]; x = x[:a] + x[b:]; q -= b - a if q >= b else 0; x = x[:q] + me + '\n\n' + x[q:]
    return x, T


def main(a):
    get = lambda o, d: a.pop(a.index(o) + 1) if o in a else d
    sub, ctx = get('-f', ''), int(get('-c', 2)); quiet, exe = '-q' in a, '--exe' in a; a = [x for x in a if x not in ('-f', '-c', '-q', '--exe')]
    module, rva = a[0], int(a[1], 16); fs = [x for x in a[2:] if x[0] != '-']; extra = [x for x in a[2:] if x[0] == '-']
    U = {(u['module'], u['src']): u for p in (cc.ROOT / 'config').glob('units*.json') for u in json.loads(p.read_text())['units']}
    def one(f):
        p = Path(f).resolve(); u = U.get((module, p.relative_to(cc.ROOT.resolve()).as_posix() if p.is_relative_to(cc.ROOT.resolve()) else ''), {})
        fl = match.PROFILES['exe' if exe or module == 'prism3d' else u.get('profile', 'dll')] + (u['flags'] if 'flags' in u else [] if u or module == 'prism3d' else ['-GX']) + extra
        try:
            if u or '#include' in p.read_text(encoding='latin1'):
                try: return measure(Obj(cc.build(p, fl)), module, rva, sub)
                except cc.CompileError as e:
                    if u: raise
                    alone = str(e)[-900:]
            else: alone = ''
            import search as S
            try: x, T = placed(module, rva, p, sub); return measure(Obj(cc.build(x, T.flags + extra, include=T.include, name=T.src.name)), module, rva, sub or T.title.split('::')[-1])
            except S.Fail as e: return alone or str(e)
        except cc.CompileError as e: return str(e)[-900:]
    with ThreadPoolExecutor(6) as ex: R = list(ex.map(one, fs))
    for f, r in zip(fs, R):
        if isinstance(r, str): print(Path(f).name, 'ERROR', r); continue
        h = r[0]; near = f" ({h['masked']:.3f} without stack offsets)" if h['masked'] - h['agree'] > .002 else ''
        print(f"{Path(f).name if len(fs) > 1 else h['name'][:100]}: size {h['ours']}/{h['size']}, {h['diff']} bytes differ, instructions agree {h['agree']:.3f}{near}{'  EQUAL (targets not proven here)' if h['equal'] else ''}")
        if len(fs) == 1 and not quiet and not h['equal']: show(r, ctx)
        if h['equal'] or len(r[2]) == len(r[3]) and h['agree'] > .95:            # also near misses: equal bytes of a call say nothing about its target
            for x, y in {(p[1].split(' ; ')[1], q[1].split(' ; ')[1]) for p, q in zip(r[2], r[3]) if ' ; ' in p[1] and ' ; ' in q[1]}:
                k = lambda z: z.replace('imp ', '').lstrip('_')
                if k(x) != k(y) and not y.startswith(('__real', '$', '`')): print('  target', x, '<->', y)
    return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
