"""Mechanical recovery of the interface loaders (vexgen\\*_if.cpp): one source file per interface, shared by every module that contains it.

  python -I tools/ifgen.py     write src/vexgen/<x>_if.cpp, config/units.json entries, bindings in config/symbols.json

Input: db/pmd_codeview.json 'interfaces' (tools/codeview.py), read from the original: which looked-up string goes to which global.
A global is bound to the name of the string stored into it; in pmd.dll that rule is confirmed by the debug symbols.
Five files (mem, messages, r, vfs, vprocess) are named by pmd's debug information, the others by us after their symbol prefix.
"""
import json, re, sys
from collections import Counter
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from pelib import ROOT, mod

CV = json.loads((ROOT / 'db/pmd_codeview.json').read_text())
CPP = {}                                                                             # pmd globals declared with C++ linkage
for s in json.loads((ROOT / 'db/pmd_symbols.json').read_text())['symbols']:
    m = re.match(r'\?(\w+)@@3', s['name'])
    if m: CPP[m[1]] = s['name']
TYPE = {d['name']: d['type'].replace(' _stat *', ' struct _stat *') for d in CV['data'] if d['type'].count('(*' + d['name'] + ')') == 1}     # real signatures, known for what pmd uses
KEY = dict((n, k) for k, n in re.findall(r'^(class|struct) (\w+);', (ROOT / 'db/pmd_types.h').read_text(), re.M))
ENUM = {m[1]: m[0] for m in re.finditer(r'^enum (\w+) \{.*?^\};', (ROOT / 'db/pmd_types.h').read_text(), re.M | re.S)}


def main():
    G = {}
    for x in CV['interfaces']: G.setdefault(tuple(f[0] for f in x['fns']), []).append(x)
    units = [u for u in json.loads((ROOT / 'config/units.json').read_text())['units'] if '/vexgen/' not in u['src']]
    sf = ROOT / 'config/symbols.json'; S = json.loads(sf.read_text()) if sf.exists() else {}
    for k in S: S[k] = {n: v for n, v in S[k].items() if not v['evidence'].startswith('GetProcAddress')}
    out = ROOT / 'src/vexgen'; out.mkdir(parents=True, exist_ok=True); used = set(); n = b = 0
    for f in out.glob('*_if.cpp'): f.unlink()
    for names, xs in sorted(G.items(), key=lambda kv: -len(kv[1])):
        pmd = xs[0]['pmd']; pre = Counter(q.split('_')[0] for q in names).most_common(1)[0][0]
        base = pmd[:-8] if pmd else pre
        while base in used: base += '2'
        used.add(base); fn = f'{base}_if_init'; pairs = [(f[0], f[2] if len(f) > 2 else f[0]) for f in xs[0]['fns']]
        sig = {v: TYPE.get(v, f'void (*{v})()') for _, v in pairs}; ids = {w for t in sig.values() for w in re.findall(r'\w+', t)}
        fwd = [f'{KEY[w]} {w};' for w in sorted(ids) if w in KEY] + [ENUM[w] for w in sorted(ids) if w in ENUM]
        cast = lambda v: sig[v].replace('(*' + v + ')', '(*)')
        decl = fwd + [''] * bool(fwd) + [f'{t};' if v in CPP else f'extern "C" {{ {t}; }}' for v, t in sig.items()]
        text = [f'// Interface table: pointers to functions of the host executable. {"File and function name: pmd.dll debug information." if pmd else "File and function name: ours."}',
                '// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.', '#include <windows.h>', *(['#include <sys/stat.h>'] if any(' stat' in t or '_stat' in t for t in sig.values()) else []), '', *decl, '', f'void {fn}(void *handle)', '{',
                *[f'\t{v} = ({cast(v)})GetProcAddress((HMODULE)handle, "{q}");' for q, v in pairs], '}', '']
        src = f'src/vexgen/{base}_if.cpp'; (ROOT / src).write_text('\n'.join(text), newline='\n')
        for x in xs:
            if not x['slots_paired']: print('unpaired', x['module'], x['rva']); continue
            D = S.setdefault(x['module'], {}); units.append({'module': x['module'], 'src': src}); n += 1; b += x['size']
            if x['module'] == 'pmd': continue
            D[f'?{fn}@@YAXPAX@Z'] = {'rva': x['rva'], 'evidence': 'GetProcAddress string sequence of the interface'}
            for (q, v), f in zip(pairs, x['fns']): D[CPP.get(v, '_' + v)] = {'rva': f[1], 'evidence': f'GetProcAddress("{q}") result stored here'}
    (ROOT / 'config/units.json').write_text('{"units": [\n' + ',\n'.join(json.dumps(u) for u in units) + '\n]}\n', newline='\n')
    sf.write_text(json.dumps(S, indent=0, sort_keys=True) + '\n', newline='\n'); print(f'{len(G)} interface files, {n} loaders, {b} bytes')


if __name__ == '__main__':
    if sys.argv[1:]: raise SystemExit(__doc__)
    main()
