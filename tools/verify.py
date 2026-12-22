"""The gate. Compiles every unit of config/units.json fresh, compares all functions, protects accepted results.

  python -I tools/verify.py            exit 1 if an accepted result is lost or a control passes wrongly
  python -I tools/verify.py --accept   additionally record new STRICT functions (integrator only)
  python -I tools/verify.py --report   coverage table
"""
import json, sys
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc, negctl
from coff import Obj
from match import PROFILES, functions, settle, extents
from pelib import ROOT, FIRST_PARTY, verify_oracles

UNITS, ACC = ROOT / 'config/units.json', ROOT / 'config/accepted.json'


def build_all(units):
    def one(u):
        try: return Obj(cc.build(ROOT / u['src'], PROFILES[u.get('profile', 'dll')] + u.get('flags', [])))
        except cc.CompileError as e: raise SystemExit(f"{u['src']}: {e}")
    with ThreadPoolExecutor(12) as ex: return list(ex.map(one, units))


def run():
    units = [u for p in sorted((ROOT / 'config').glob('units*.json')) for u in json.loads(p.read_text())['units']]
    objs = build_all(units)
    fns = [f for u, o in zip(units, objs) for f in functions(o, u['module'], u['src'])]
    return units, objs, settle(fns)


def rows(fns):
    """One row per address: a COMDAT compiled into several units counts once; two names on one address (ICF) count once too."""
    best = {}
    for f in fns:
        if f.state in ('STRICT', 'RELOC_NORMALIZED'):
            k = (f.module, f.rva); 
            if k not in best or best[k].state != 'STRICT' and f.state == 'STRICT': best[k] = f
    return best


def overlaps(best):
    out = []; by = defaultdict(list)
    for (k, r), f in best.items(): by[k].append((r, r + len(f.data), f.name))
    for k, v in by.items():
        v.sort(); out += [(k, a[2], b[2]) for a, b in zip(v, v[1:]) if b[0] < a[1]]
    return out


def main(a):
    print('oracles verified:', verify_oracles()); cc.check_pins()
    ok = negctl.run(); units, objs, fns = run(); best = rows(fns)
    if overlaps(best): print('OVERLAP', overlaps(best)); ok = False
    acc = json.loads(ACC.read_text()) if ACC.exists() else {}
    have = {f'{k}:{r:#x}': f for (k, r), f in best.items() if f.state == 'STRICT'}
    lost = [k for k in acc if k not in have or len(have[k].data) != acc[k]['size']]
    for k in lost: print('LOST', k, acc[k]['name'])
    c = Counter((f.module, f.state) for f in best.values()); bad = [f for f in fns if f.state == 'MISMATCH']
    print('strict', len(have), 'of which new', len(set(have) - set(acc)), '| reloc-normalized', sum(v for (m, s), v in c.items() if s != 'STRICT'), '| mismatch', len(bad))
    if '--report' in a:
        lib = {}
        for k in FIRST_PARTY:
            fs = [f for (m, r), f in best.items() if m == k and f.state == 'STRICT']; e = extents(k, True)
            print(f"  {k:<10} {len(fs):5} / {len(e) or '?':>5} functions   {sum(e.get(f.rva, len(f.data)) for f in fs):7} / {sum(e.values()) or '?':>7} bytes")
        for f in bad: print('  MISMATCH', f.module, f.unit, f.name, f.why[:120])
        for f in best.values():
            if f.state != 'STRICT': print('  RELOC_NORMALIZED', f.module, f.name, f.why[:160])
    for f in best.values():
        if f.edited: print('  EDITED BY GOG (compared with unedited 1.0.1)', f.module, hex(f.rva), f.name, f.state)
    if '--accept' in a and ok and not lost:
        acc.update({k: {'name': f.name, 'size': len(f.data), 'unit': f.unit} for k, f in have.items()})
        ACC.write_text('{\n' + ',\n'.join(f'{json.dumps(k)}: {json.dumps(acc[k])}' for k in sorted(acc)) + '\n}\n'); print('accepted', len(acc))
    print('GATE', 'PASS' if ok and not lost else 'FAIL'); return 0 if ok and not lost else 1


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
