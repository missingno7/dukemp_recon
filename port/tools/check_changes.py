"""Do the changes of port/overlay.json keep the machine code?  Every unit is compiled with Visual C++ 6 as it is and with the changes; the objects are compared.

  python -I port/tools/check_changes.py [-v]     about a minute; exit code 1 if code, data or the target of a reference differs

Differences that only concern the name of a symbol are listed apart (a changed argument type changes the decorated name).
"""
import collections, json, re, shutil, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]; sys.path.insert(0, str(ROOT / 'tools'))
import cc
from coff import Obj
from match import PROFILES
NEW = ROOT / 'build/run/changed_src'
SKIP = ('.debug', '.drectve')


def parts(b):
    """{name of the function or datum: (bytes, references)}"""
    o = Obj(b); at = collections.defaultdict(list)
    for s in o.symbols.values():
        if s.section > 0 and not s.name.startswith('.'): at[s.section].append(s)
    r = {}
    for s in o.sections:
        if s.name.startswith(SKIP): continue
        n = min(at[s.index], key=lambda x: (x.value, x.name)).name if at[s.index] else ''
        r.setdefault((s.name, re.sub(r'\$S?[GTL]?\d+', '$', n)), []).append((s.data, [(x.off, x.type, re.sub(r'\$S?[GTL]?\d+', '$', o.symbols[x.sym].name)) for x in s.relocs]))
    return r


def main():
    shutil.rmtree(NEW, ignore_errors=True); shutil.copytree(ROOT / 'src', NEW / 'src'); touched = set()
    for c in json.loads((ROOT / 'port/overlay.json').read_text(encoding='utf8'))['changes']:
        if c.get('port_only'): continue  # never for src/
        for f, old, new, *_ in c['edits']:
            if f.startswith('near/'): continue  # not matched yet, so there is no machine code to keep
            p = NEW / f; t = p.read_text(encoding='latin1').replace('\r\n', '\n'); touched.add(f); p.write_bytes(t.replace(old, new).encode('latin1'))
    for f, edits in json.loads((ROOT / 'port/offsets.json').read_text(encoding='utf8')).items():
        p = NEW / f; t = p.read_text(encoding='latin1').replace('\r\n', '\n'); touched.add(f)
        for old, new in edits: t = t.replace(old, new, 1)
        p.write_bytes(t.encode('latin1'))
    units = [u for p in sorted((ROOT / 'config').glob('units*.json')) for u in json.loads(p.read_text())['units'] if u['src'].endswith('.cpp')]
    def one(u):
        fl = PROFILES[u.get('profile', 'dll')] + u.get('flags', [])
        try: a = parts(cc.build(ROOT / u['src'], fl)); b = parts(cc.build(NEW / u['src'], fl, include=(NEW / 'src', NEW / 'src/include')))
        except cc.CompileError as e: return u['src'], [str(e)[-400:]], []
        bad, name = [], []
        for k in a.keys() | b.keys():
            x, y = a.get(k), b.get(k)
            if x == y: continue
            if x and y and [i[0] for i in x] == [i[0] for i in y] and [[r[:2] for r in i[1]] for i in x] == [[r[:2] for r in i[1]] for i in y]: name.append(k[1]); continue
            if (not x or not y) and any(v == (x or y) or [i[0] for i in v] == [i[0] for i in (x or y)] for w in (a, b) for q, v in w.items() if q != k and q not in (b if w is a else a)): name.append(k[1]); continue
            bad.append(f'{k[0]} {k[1]}: {sum(len(i[0]) for i in x or [])} -> {sum(len(i[0]) for i in y or [])} bytes')
        return u['src'], bad, name
    with ThreadPoolExecutor(6) as ex: r = list(ex.map(one, units))
    bad = [x for x in r if x[1]]
    for f, b, _ in bad: print('DIFFERENT', f); [print('   ', x) for x in b]
    if '-v' in sys.argv:
        for f, _, n in r:
            if n: print('name only', f, n)
    print(f'{len(units)} units, {len(touched)} files changed, {len(bad)} units with other code, {sum(bool(x[2]) for x in r)} with other names only'); sys.exit(bool(bad))


if __name__ == '__main__': main()
