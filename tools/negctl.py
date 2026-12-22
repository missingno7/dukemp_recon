"""Negative controls: a known STRICT function set is damaged in one way at a time; the comparator must reject every damage."""
import copy, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc
from coff import Obj
from match import PROFILES, functions, settle, DIR32, REL32, known
from pelib import ROOT

SRC = ROOT / 'tools/controls/control.cpp'   # small p3shared functions with a call, a float constant and a global


def fresh(data):
    return list(functions(Obj(data), 'p3shared'))


def pick(fs, n): return next(f for f in fs if n in f.name)


def generated():
    """Controls on the generated duke_base records: initialised private data, records defined by the unit, placement of _$E functions."""
    src = (ROOT / 'src/duke_base/classes/area_damage_e.cpp').read_text(); out = []
    def state(text):
        fs = settle(list(functions(Obj(cc.build(text, PROFILES['dll'] + ['-GX'])), 'duke_base', 'ctl')))
        return [f for f in fs if '_$E' in f.name]
    import re
    from concurrent.futures import ThreadPoolExecutor
    m = re.search(r'static const float (\w+) = ([\d.]+)f;', src); r = re.search(r'= \{ &(\w+)::(evd_\w+), "(\w+)"', src); own = re.search(r'evalue_def_t (\w+::evd_\w+) = \{ &', src)[1]
    bad = [('wrong value of a private constant', m[0], f'static const float {m[1]} = {float(m[2]) + 1}f;'), ('wrong string in a record', f'"{r[3]}"', f'"{r[3]}x"'),
           ('wrong link between records', f'= {{ &{r[1]}::{r[2]}', f'= {{ &{own}'), ('wrong member offset in a record', ', -1, offsetof(', ', -1, 4 + offsetof(')]
    assert all(a in src for _, a, _ in bad)
    with ThreadPoolExecutor(5) as ex: res = list(ex.map(state, [src] + [src.replace(a, b, 1) for _, a, b in bad]))
    n = sum(f.state == 'STRICT' for f in res[0]); out.append(('generated records strict', n >= 6 and all(f.state != 'MISMATCH' for f in res[0])))
    out += [(l, sum(f.state == 'STRICT' for f in x) < n) for (l, _, _), x in zip(bad, res[1:])]
    from verify import overlaps
    from types import SimpleNamespace as N
    out.append(('overlapping extents', bool(overlaps({('m', 0): N(data=bytes(17), name='a'), ('m', 16): N(data=bytes(4), name='b')})) and not overlaps({('m', 0): N(data=bytes(16), name='a'), ('m', 16): N(data=bytes(4), name='b')})))
    return out


def run(verbose=False):
    data = cc.build(SRC, PROFILES['dll']); base = settle(fresh(data)); names = {f.name for f in base}
    good = {f.name for f in base if f.state == 'STRICT'}; out = []
    out.append(('positive control: all strict', len(good) >= 6 and all(f.state in ('STRICT', 'UNPLACED') for f in base)))
    def damaged(label, target, fn, **kw):
        fs = fresh(data); f = pick(fs, target); fn(f, fs); settle(fs, **kw); out.append((label, pick(fs, target).state != 'STRICT'))
    call = lambda f: next(i for i, (o, y, t) in enumerate(f.relocs) if t == REL32)
    dire = lambda f: next(i for i, (o, y, t) in enumerate(f.relocs) if t == DIR32)
    def flip(f, fs): d = bytearray(f.data); d[1] ^= 1; f.data = bytes(d)
    def wrongcall(f, fs):
        i = call(f); o, y, t = f.relocs[i]; z = copy.copy(y); z.name = '?remove_all@vptrlist_t@@QAEXXZ'; f.relocs[i] = (o, z, t)
    def addend(f, fs):
        i = dire(f); o, _, _ = f.relocs[i]; d = bytearray(f.data); struct.pack_into('<I', d, o, struct.unpack_from('<I', d, o)[0] + 4); f.data = bytes(d)
    def dropreloc(f, fs):
        i = dire(f); o, _, _ = f.relocs.pop(i); from_ = known('p3shared')[f.name][0]
        from pelib import mod
        d = bytearray(f.data); d[o:o + 4] = mod('p3shared').read(from_ + o, 4); f.data = bytes(d)        # bytes now equal, relocation missing
    def wrongglobal(f, fs):
        i = dire(f); o, y, t = f.relocs[i]; z = copy.copy(y); z.name = '_mult_vector_matrix'; f.relocs[i] = (o, z, t)
    def wrongconst(f, fs):
        s = next(s for s in f.obj.sections if s.name.startswith('.rdata')); s.data = bytes(4)
    damaged('wrong global', 'mult_point@', wrongglobal)
    damaged('wrong float constant', 'expand@bsphere', wrongconst)
    def short(f, fs): f.data = f.data[:-16]
    def longer(f, fs):
        from pelib import mod
        r = known('p3shared')[f.name][0]; f.data = mod('p3shared').read(r, len(f.data) + 16); f.relocs = []
    def otherbody(f, fs): f.name = '?normalize@quat_t@@QAEAAV1@XZ'
    damaged('one flipped byte', 'expand@bsphere', flip)
    damaged('wrong call target', 'get_udata', wrongcall)
    damaged('wrong addend on a global', 'mult_point@', addend)
    damaged('missing relocation with equal bytes', 'mult_point@', dropreloc)
    damaged('truncated body', 'normalize@', short)
    damaged('extent runs into the next function', 'invert@quat', longer)
    fs = fresh(data); f = pick(fs, 'invert@quat'); f.name = '??Yquat_t@@IAEAAV0@ABV0@@Z'; settle(fs); out.append(('right body under a wrong name', f.state != 'STRICT'))
    fs = fresh(data); settle(fs, exclude={y.name for f in fs for _, y, _ in f.relocs}); out.append(('unknown target is not strict', pick(fs, 'get_udata').state == 'RELOC_NORMALIZED'))
    out += generated()
    ok = all(v for _, v in out)
    for n, v in out:
        if verbose or not v: print(f"  {'ok  ' if v else 'FAIL'} {n}")
    print(f'negative controls: {sum(v for _, v in out)}/{len(out)}'); return ok


if __name__ == '__main__': sys.exit(0 if run(True) else 1)
