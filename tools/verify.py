"""The gate. Compiles every unit of config/units.json fresh, compares all functions, protects accepted results.

  python -I tools/verify.py            exit 1 if an accepted result is lost or a control passes wrongly
  python -I tools/verify.py --accept   additionally record new STRICT functions (integrator only)
  python -I tools/verify.py --report   coverage table
"""
import bisect, json, os, re, subprocess, sys
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import asmlist, cc, nasm
from coff import Obj
from match import PROFILES, functions, settle, extents, known
from pelib import ROOT, FIRST_PARTY, THIRD_PARTY, verify_oracles

UNITS, ACC = ROOT / 'config/units.json', ROOT / 'config/accepted.json'


def build_all(units):
    def one(u):
        try: return Obj(cc.build(ROOT / u['src'], PROFILES[u.get('profile', 'dll')] + u.get('flags', [])))
        except cc.CompileError as e: raise SystemExit(f"{u['src']}: {e}")
    with ThreadPoolExecutor(max(4, (os.cpu_count() or 8) * 5 // 8)) as ex: return list(ex.map(one, units))


def run(build=build_all):
    units = [u for p in sorted((ROOT / 'config').glob('units*.json')) for u in json.loads(p.read_text())['units']]
    objs = build(units)
    fns = [f for u, o in zip(units, objs) for f in functions(o, u['module'], u['src'])]
    asm = nasm.build(); fns += [f for u, o in asm for f in functions(o, u['module'], u['src'])]
    return units + [u for u, _ in asm], asm, settle(fns)


def rows(fns):
    """One row per address: a COMDAT compiled into several units counts once; two names on one address (ICF) count once too."""
    best = {}
    for f in fns:
        if f.state in ('STRICT', 'RELOC_NORMALIZED'):
            k = (f.module, f.rva); 
            if k not in best or best[k].state != 'STRICT' and f.state == 'STRICT': best[k] = f
    return best


def plain(name): return re.sub(r'^.*\|_\$E\d+$', '|_$E', name)                          # initialisers have no original name: their number and unit are ours and may change


def lost_from(acc, names):
    """accepted entries that are no longer STRICT with the same size, the same name and (for unit-private names) the same unit"""
    return [k for k in acc if (len_ := names.get(k, {}).get(plain(acc[k]['name']))) is None or len_ != acc[k]['size']]


def renamed(acc, names, listed=None):
    """(accepted entries under their new names, problems). config/renames.json lists every change of a name we invented. A listed change counts only if the
    original does not name the old one and the function is STRICT under the new name at the same address with the same size. --accept makes it permanent."""
    if listed is None: p = ROOT / 'config/renames.json'; listed = json.loads(p.read_text()) if p.exists() else []
    acc = dict(acc); bad = []
    for x in listed:
        k = x['at']; e = acc.get(k); hard = known(k.split(':')[0]).get(x['old'])
        if e is None or e['name'] != x['old']:
            follow = [x['new']]                                              # renamed again later: A to B, then B to C
            for y in listed[listed.index(x) + 1:]:
                if y['at'] == k and y['old'] == follow[-1]: follow.append(y['new'])
            if e is None or e['name'] not in follow: bad.append((k, 'no accepted entry has the old name'))
        elif hard and not hard[1].startswith('binding'): bad.append((k, f'{x["old"]} is an original name ({hard[1]})'))
        elif not x.get('why'): bad.append((k, 'no reason given'))
        elif names.get(k, {}).get(plain(x['new'])) != e['size']: bad.append((k, f'not STRICT as {x["new"]}'))
        else: acc[k] = {**e, 'name': x['new']}
    return acc, bad


def overlaps(best):
    out = []; by = defaultdict(list)
    for (k, r), f in best.items(): by[k].append((r, r + len(f.data), f.name))
    for k, v in by.items():
        v.sort(); out += [(k, a[2], b[2]) for a, b in zip(v, v[1:]) if b[0] < a[1]]
    return out


def cleanup(f):
    """{address: size} of the census extents that hold the exception code (unwind funclets, handler) of a function. match.check has compared these bytes and their targets as part of
    the function, at the place the original's own tables give. Only a STRICT function has any; an extent counts only if it lies completely inside what was compared."""
    if f.state != 'STRICT' or not f.extra: return {}
    e = extents(f.module, True); at = sorted(e)
    return {r: e[r] for base, n in f.extra.items() for r in at[bisect.bisect_left(at, base):bisect.bisect_left(at, base + n)] if r + e[r] <= base + n}


def judge(units, asm, fns, a):
    """(passed, {address: function} of the strict ones). tools/lane.py uses the same judgement."""
    ok = True; best = rows(fns)
    if overlaps(best): print('OVERLAP', overlaps(best)); ok = False
    acc = json.loads(ACC.read_text()) if ACC.exists() else {}
    have = {f'{k}:{r:#x}': f for (k, r), f in best.items() if f.state == 'STRICT'}
    names = defaultdict(dict)
    for f in fns:
        if f.state == 'STRICT': names[f'{f.module}:{f.rva:#x}'][plain(f.name)] = len(f.data)
    for k, f in have.items():
        if both := [hex(r) for r in cleanup(f) if f'{f.module}:{r:#x}' in have]: print('COUNTED TWICE', k, both); ok = False
    acc, wrong = renamed(acc, names); lost = lost_from(acc, names)
    for x in wrong: print('RENAME', *x); ok = False
    if len({(u['module'], u['src']) for u in units}) != len(units): print('UNIT LISTED TWICE'); ok = False
    for x in asmlist.scan(): print('FORBIDDEN', *x); ok = False
    files = nasm.check(fns, asm)
    for x in files: print('ASSEMBLER FILE', *x); ok = False
    for n, w in asmlist.mark(fns, None, units, {x for y in files for x in y}):
        print('ASSEMBLY', n, w); ok &= w.startswith('no matching')
    for k in lost: print('LOST', k, acc[k]['name'])
    c = Counter((f.module, f.state) for f in best.values()); bad = [f for f in fns if f.state == 'MISMATCH']
    print('strict', len(have), 'of which new', len(set(have) - set(acc)), '| reloc-normalized', sum(v for (m, s), v in c.items() if s != 'STRICT'), '| mismatch', len(bad))
    self_ = [f for f in have.values() if f.self]; amb = [f for f in have.values() if f.folded]
    print(f'  of the strict functions {len(self_)} ({sum(len(f.data) for f in self_)} bytes) have a target whose identity rests on our own source being consistent; {len(amb)} refer to code the linker folded under several names')
    if '--report' in a:
        for k in FIRST_PARTY + THIRD_PARTY:
            fs = [f for (m, r), f in best.items() if m == k and f.state == 'STRICT']; e = extents(k, True)
            print(f"  {k:<10} {len(fs):5} / {len(e) or '?':>5} functions   {sum(e.get(f.rva, len(f.data)) for f in fs):7} / {sum(e.values()) or '?':>7} bytes")
        for f in bad: print('  MISMATCH', f.module, f.unit, f.name, f.why[:120])
        for f in best.values():
            if f.state != 'STRICT': print('  RELOC_NORMALIZED', f.module, f.name, f.why[:160])
    for f in best.values():
        if f.edited: print('  EDITED BY GOG (compared with unedited 1.0.1)', f.module, hex(f.rva), f.name, f.state)
    if '--accept' in a and ok and not lost:
        acc.update({k: {'name': f.name, 'size': len(f.data), 'unit': f.unit, **({'self': 1} if f.self else {}), **({'folded': 1} if f.folded else {}), **({'asm': f.asm} if getattr(f, 'asm', '') else {}), **({'cleanup': {hex(r): n for r, n in sorted(cleanup(f).items())}} if f.extra else {})} for k, f in have.items()})
        ACC.write_text('{\n' + ',\n'.join(f'{json.dumps(k)}: {json.dumps(acc[k])}' for k in sorted(acc)) + '\n}\n'); print('accepted', len(acc))
    return ok and not lost, have


def main(a):
    print('oracles verified:', verify_oracles()); cc.check_pins()
    side = [subprocess.Popen([sys.executable, '-I', str(ROOT / 'tools' / t.split()[0]), *t.split()[1:]], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) for t in ('negctl.py', 'attacks.py', 'nasm.py --control', 'masm.py --control')]   # in parallel with the build
    fns = run(); ok = True
    for p in side: print(p.communicate()[0].rstrip()); ok &= p.returncode == 0
    if not ok: a = [x for x in a if x != '--accept']
    ok &= judge(*fns, a)[0]; print('GATE', 'PASS' if ok else 'FAIL'); return 0 if ok else 1


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
