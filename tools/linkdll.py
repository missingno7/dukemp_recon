"""Link a module whose source is complete and compare the whole file with the original.

  python -I tools/linkdll.py [-v] [--order] [MODULE...]

--order places the functions named under `misplaced` with a linker order file. That is a diagnosis (is everything else right?), never a proof.

Import libraries are made from the export tables of the original neighbours (names only, no code). Reported: every section, the image as a whole,
and the differing places. Time stamps say when a file was built; they are listed separately and never patched.
"""
import shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc
from libsrc import linker
from pelib import ROOT, Module, mod
from verify import build_all
import json, pefile

DLLS = {'client': dict(order=['client.cpp', 'r_if.cpp', 'mem_if.cpp', 'wm_if.cpp', 'snd_if.cpp', 'sys_if.cpp', 'inp_if.cpp', 'messages_if.cpp', 'vprocess_if.cpp', 'spawn_if.cpp', 'script_if.cpp', 'cview.cpp'], uses=['p3shared'], libs=['kernel32.lib'], options=['/opt:ref'],
                       misplaced=['?draw@client_proc_t@@QAEXXZ', '?update@client_proc_t@@QAEXXZ', '??0client_proc_t@@QAE@PAX@Z', '??_Gclient_proc_t@@UAEPAXI@Z', '??3@YAXPAX@Z'])}
OUT = ROOT / 'build/linkdll'


def implib(key, d):
    """import library of an original module"""
    f = Path(mod(key).path).name if hasattr(mod(key), 'path') else f'{key}.dll'; ex = pefile.PE(data=mod(key).data).DIRECTORY_ENTRY_EXPORT.symbols
    (d / f'{key}.def').write_text(f'LIBRARY "{f}"\nEXPORTS\n' + ''.join(f'  {e.name.decode()} @{e.ordinal}\n' for e in ex if e.name))
    run(d, 'LIB.EXE', '/nologo', f'/def:{key}.def', '/machine:ix86', f'/out:{key}.lib')
    return f'{key}.lib'


def run(d, exe, *a):
    p = linker(cc.TREE); p = p if exe == 'LINK.EXE' else cc.TREE / 'VC98/BIN' / exe
    r = subprocess.run([str(p), *a], cwd=d, env=cc.env(d), capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if r.returncode: raise SystemExit(f'{exe}: {r.stdout}{r.stderr}')


def link(key, order=False):
    c = DLLS[key]; d = OUT / key; shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True)
    units = {Path(u['src']).name: u for p in (ROOT / 'config').glob('units*.json') for u in json.loads(p.read_text())['units'] if u['module'] == key}
    if set(units) != set(c['order']): raise SystemExit(f'{key}: link order does not name the units {sorted(units)}')
    objs = []
    for n in c['order']:
        u = units[n]; from match import PROFILES
        o = d / (Path(n).stem + '.obj'); o.write_bytes(cc.build(ROOT / u['src'], PROFILES[u.get('profile', 'dll')] + u.get('flags', []))); objs.append(o.name)
    (d / 'order.txt').write_text('\n'.join(c['misplaced']) + '\n')
    libs = [implib(k, d) for k in c['uses']]
    run(d, 'LINK.EXE', '/nologo', '/dll', '/machine:I386', *c['options'], *(['/order:@order.txt'] if order else []), f'/out:{key}.dll', f'/implib:{key}.imp.lib', f'/map:{key}.map', *objs, *libs, *c['libs'])
    return d / f'{key}.dll'


def stamps(data):
    """file offsets of the time stamps"""
    p = pefile.PE(data=data); out = {p.FILE_HEADER.get_file_offset() + 4: 'file header'}
    for i, n in ((0, 'export directory'), (6, 'debug directory')):
        q = p.OPTIONAL_HEADER.DATA_DIRECTORY[i]
        if q.VirtualAddress: out[p.get_offset_from_rva(q.VirtualAddress) + 4] = n
    return out


def compare(key, path, v=False):
    a, b = mod(key).data, path.read_bytes(); st = stamps(a); hole = {o + i for o in st for i in range(4)}
    diff = [i for i in range(min(len(a), len(b))) if a[i] != b[i] and i not in hole]; p = pefile.PE(data=a)
    print(f'{key}.dll: {len(a)} bytes, built {len(b)}; {len(diff)} bytes differ outside {len(st)} time stamps' + (': IDENTICAL' if not diff and len(a) == len(b) and st == stamps(b) else ''))
    for s in p.sections:
        lo, n = s.PointerToRawData, s.SizeOfRawData; k = sum(lo <= i < lo + n for i in diff); print(f"  {s.Name.rstrip(bytes(1)).decode():<8}{n:6} bytes, {k} differ")
    print(f'  headers {sum(i < p.sections[0].PointerToRawData for i in diff)} differ')
    if v:
        runs = []
        for i in diff:
            if runs and i - runs[-1][1] < 8: runs[-1][1] = i
            else: runs.append([i, i])
        for lo, hi in runs[:40]: print(f'   {lo:#x}: {a[lo:hi + 1][:24].hex()} | {b[lo:hi + 1][:24].hex()}')
    return bool(diff) or len(a) != len(b)


def main(a):
    v = '-v' in a; order = '--order' in a; ks = [x for x in a if x[0] != '-'] or list(DLLS)
    if order: print('DIAGNOSIS with an order file; not a proof')
    return int(any([compare(k, link(k, order), v) for k in ks]))


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
