"""The gate. Compiles every unit of config/units.json fresh, compares all functions, protects accepted results.

  python -I tools/verify.py            exit 1 if an accepted result is lost or a control passes wrongly
  python -I tools/verify.py --accept   additionally record new STRICT functions (integrator only)
  python -I tools/verify.py --report   coverage table
"""
import json, os, re, subprocess, sys
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc
from coff import Obj
from match import PROFILES, functions, settle, extents
from pelib import ROOT, FIRST_PARTY, verify_oracles

UNITS, ACC = ROOT / 'config/units.json', ROOT / 'config/accepted.json'


def build_all(units):
    def one(u):
        try: return Obj(cc.build(ROOT / u['src'], PROFILES[u.get('profile', 'dll')] + u.get('flags', [])))
        except cc.CompileError as e: raise SystemExit(f"{u['src']}: {e}")
    with ThreadPoolExecutor(max(4, (os.cpu_count() or 8) * 5 // 8)) as ex: return list(ex.map(one, units))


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


def plain(name): return re.sub(r'^.*\|_\$E\d+$', '|_$E', name)                          # initialisers have no original name: their number and unit are ours and may change


def lost_from(acc, names):
    """accepted entries that are no longer STRICT with the same size, the same name and (for unit-private names) the same unit"""
    return [k for k in acc if (len_ := names.get(k, {}).get(plain(acc[k]['name']))) is None or len_ != acc[k]['size']]


def forbidden(files=None):
    """No machine code in source: every tracked source and header, comments removed."""
    out = []
    for p in files or [p for p in (ROOT / 'src').rglob('*') if p.suffix in ('.cpp', '.c', '.h', '.inl')]:
        t = re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"', ' ', p if isinstance(p, str) else p.read_text(encoding='latin1'), flags=re.S)
        if x := re.search(r'\b_{0,2}(asm|emit)\b|\bnaked\b|#\s*pragma\s+(code_seg|comment)', t): out.append((str(p)[-60:], x[0]))
    return out


def overlaps(best):
    out = []; by = defaultdict(list)
    for (k, r), f in best.items(): by[k].append((r, r + len(f.data), f.name))
    for k, v in by.items():
        v.sort(); out += [(k, a[2], b[2]) for a, b in zip(v, v[1:]) if b[0] < a[1]]
    return out


def main(a):
    print('oracles verified:', verify_oracles()); cc.check_pins()
    side = [subprocess.Popen([sys.executable, '-I', str(ROOT / 'tools' / t)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) for t in ('negctl.py', 'attacks.py')]   # in parallel with the build
    ok = True; units, objs, fns = run(); best = rows(fns)
    for p in side: print(p.communicate()[0].rstrip()); ok &= p.returncode == 0
    if overlaps(best): print('OVERLAP', overlaps(best)); ok = False
    acc = json.loads(ACC.read_text()) if ACC.exists() else {}
    have = {f'{k}:{r:#x}': f for (k, r), f in best.items() if f.state == 'STRICT'}
    names = defaultdict(dict)
    for f in fns:
        if f.state == 'STRICT': names[f'{f.module}:{f.rva:#x}'][plain(f.name)] = len(f.data)
    lost = lost_from(acc, names)
    if len({(u['module'], u['src']) for u in units}) != len(units): print('UNIT LISTED TWICE'); ok = False
    for x in forbidden(): print('FORBIDDEN', *x); ok = False
    for k in lost: print('LOST', k, acc[k]['name'])
    c = Counter((f.module, f.state) for f in best.values()); bad = [f for f in fns if f.state == 'MISMATCH']
    print('strict', len(have), 'of which new', len(set(have) - set(acc)), '| reloc-normalized', sum(v for (m, s), v in c.items() if s != 'STRICT'), '| mismatch', len(bad))
    self_ = [f for f in have.values() if f.self]; amb = [f for f in have.values() if f.folded]
    print(f'  of the strict functions {len(self_)} ({sum(len(f.data) for f in self_)} bytes) have a target whose identity rests on our own source being consistent; {len(amb)} refer to code the linker folded under several names')
    if '--report' in a:
        for k in FIRST_PARTY:
            fs = [f for (m, r), f in best.items() if m == k and f.state == 'STRICT']; e = extents(k, True)
            print(f"  {k:<10} {len(fs):5} / {len(e) or '?':>5} functions   {sum(e.get(f.rva, len(f.data)) for f in fs):7} / {sum(e.values()) or '?':>7} bytes")
        for f in bad: print('  MISMATCH', f.module, f.unit, f.name, f.why[:120])
        for f in best.values():
            if f.state != 'STRICT': print('  RELOC_NORMALIZED', f.module, f.name, f.why[:160])
    for f in best.values():
        if f.edited: print('  EDITED BY GOG (compared with unedited 1.0.1)', f.module, hex(f.rva), f.name, f.state)
    if '--accept' in a and ok and not lost:
        acc.update({k: {'name': f.name, 'size': len(f.data), 'unit': f.unit, **({'self': 1} if f.self else {}), **({'folded': 1} if f.folded else {})} for k, f in have.items()})
        ACC.write_text('{\n' + ',\n'.join(f'{json.dumps(k)}: {json.dumps(acc[k])}' for k in sorted(acc)) + '\n}\n'); print('accepted', len(acc))
    print('GATE', 'PASS' if ok and not lost else 'FAIL'); return 0 if ok and not lost else 1


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
