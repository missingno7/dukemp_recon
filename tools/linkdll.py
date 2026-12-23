"""Link a module from the units of config/ and compare the whole file with the original.

  python -I tools/linkdll.py [-v] [--force] [--overlay DIR] [MODULE...]

Default: every module of DLLS whose source is complete. Reported: every section, the image as a whole, the Rich header (objects by compiler, number of
imports), the imports in order, and with -v the differing places. Time stamps say when a file was built; they are listed separately and never patched.
--force links although functions are still missing (/force:unresolved). That is a diagnosis of order, objects and data, never a match.
--overlay DIR takes config/ and src/ files from DIR where they exist there, from the project otherwise.

Import libraries are made from the export tables of the original neighbours (names only, no code), without ordinals: the original import tables have names. Variables are marked DATA.
"""
import re, shutil, struct, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc
from libsrc import linker
from pelib import PATHS, ROOT, Module, mod
from match import PROFILES
import json, pefile

DX = 'C:/tools/dx8sdk/lib/'          # DirectX 8.0. dx8, input and ds8 were linked with the libraries of 8.1 (compiler builds 9178 and 9210 in the Rich header)
# objects: link order. None: an object of which nothing is left, not identified. libs: order of the command line; a module key stands for its import library.
DLLS = {
    'client': dict(objects=['camera.cpp', 'client.cpp', 'cview.cpp', None], libs=['kernel32.lib', 'p3shared'], complete=True),
    'skmod': dict(objects=['skmod_dll.cpp', 'skmod.cpp'], libs=['kernel32.lib', 'granny', 'p3shared']),
    'psm': dict(objects=['psm_dll.cpp', 'psm_info.cpp', 'psm.cpp', 'psm_loader.cpp'], libs=['kernel32.lib', 'p3shared']),
    'pmd': dict(objects=['model_inst.cpp', 'normgen.cpp', 'pmd_dll.cpp', 'pmd_drv.cpp', 'pmd_loader.cpp'], libs=['kernel32.lib', 'p3shared'], options=['/debug', '/pdb:none', '/opt:noref']),
    'dx8': dict(objects=['dx8_dll.cpp', 'dx8.cpp'], libs=['kernel32.lib', DX + 'd3d8.lib', 'p3shared']),
    'gl': dict(objects=['gl_dll.cpp', 'gl.cpp', 'gl_read.cpp'], libs=['kernel32.lib', 'user32.lib', 'gdi32.lib', 'p3shared']),
    'input': dict(objects=['input.cpp', 'input_dll.cpp'], libs=[DX + 'dxguid.lib', DX + 'dinput8.lib', 'kernel32.lib', 'p3shared']),
    'loaders': dict(objects=['ld_bmp.cpp', 'ld_def.cpp', 'ld_font.cpp', 'ld_jpg.cpp', 'ld_pcx.cpp', 'ld_png.cpp', 'ld_script.cpp', 'ld_shd.cpp', 'ld_tga.cpp', 'ld_vtx.cpp', 'loaders_dll.cpp', 'ld_plain.cpp', 'script_proc.cpp', 'shd_proc.cpp'], libs=['kernel32.lib', 'p3shared']),
}
OUT = ROOT / 'build/linkdll'


def implib(key, d):
    """import library of an original module"""
    f = Path(mod(key).path).name; ex = [e for e in pefile.PE(data=mod(key).data).DIRECTORY_ENTRY_EXPORT.symbols if e.name]; ns = [e.name.decode() for e in ex]
    dat = {e.name.decode() for e in ex if not mod(key).in_text(e.address)}          # variables: no jump for them, /opt:noref (pmd) would keep it
    if all(re.match(r'_\w+@\d+$', n) for n in ns):          # LIB /def cannot make these names: link empty __stdcall functions
        args = lambda n: ', '.join(['int'] * (int(n.split('@')[1]) // 4)) or 'void'
        (d / f'{key}_stub.obj').write_bytes(cc.build(''.join(f'extern "C" __declspec(dllexport) void __stdcall {n[1:].split("@")[0]}({args(n)}) {{}}\n' for n in ns), PROFILES['dll']))
        run(d, 'LINK.EXE', '/nologo', '/dll', '/machine:I386', '/noentry', '/nodefaultlib', f'/out:{f}', f'/implib:{key}.lib', f'{key}_stub.obj'); return f'{key}.lib'
    (d / f'{key}.def').write_text(f'LIBRARY "{f}"\nEXPORTS\n' + ''.join(f'  {n}{" DATA" if n in dat else ""}\n' for n in ns))
    run(d, 'LIB.EXE', '/nologo', f'/def:{key}.def', '/machine:ix86', f'/out:{key}.lib')
    return f'{key}.lib'


def run(d, exe, *a, force=False):
    p = linker(cc.TREE); p = p if exe == 'LINK.EXE' else cc.TREE / 'VC98/BIN' / exe
    r = subprocess.run([str(p), *a], cwd=d, env=cc.env(d), capture_output=True, text=True, errors='replace', stdin=subprocess.DEVNULL)
    if force: return sorted({x[0] or x[1] for x in re.findall(r'unresolved external symbol (?:"[^"]*" \((\S+)\)|(\S+))', r.stdout)})
    if r.returncode: raise SystemExit(f'{exe}: {r.stdout}{r.stderr}')


def link(key, force=False, over=None):
    c = DLLS[key]; d = OUT / key; shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True); top = ROOT
    if over:                                                   # a merged copy: headers include their neighbours
        top = OUT / 'tree'; shutil.rmtree(top, ignore_errors=True)
        for r in (ROOT, Path(over)):
            for x in ('src', 'config'):
                if (r / x).exists(): shutil.copytree(r / x, top / x, dirs_exist_ok=True)
    units = {Path(u['src']).name: u for p in (top / 'config').glob('units*.json') for u in json.loads(p.read_text())['units'] if u['module'] == key}
    if set(units) != set(filter(None, c['objects'])): raise SystemExit(f'{key}: the link order names {sorted(filter(None, c["objects"]))}, config/ has the units {sorted(units)}')
    objs = []
    for i, n in enumerate(c['objects']):
        o = d / (f'{Path(n).stem}.obj' if n else f'unknown{i}.obj'); u = units.get(n)
        o.write_bytes(cc.build(top / u['src'], PROFILES[u.get('profile', 'dll')] + u.get('flags', []), include=(top / 'src', top / 'src/include')) if u else cc.build('', PROFILES['dll'])); objs.append(o.name)
    libs = [implib(x, d) if x in PATHS else x for x in c['libs']]
    # the libraries of the project settings come first, the C runtime last (default library of the objects)
    miss = run(d, 'LINK.EXE', *libs, '/nologo', '/dll', '/machine:I386', *c.get('options', ['/opt:ref']), *(['/force:unresolved'] if force else []), f'/out:{key}.dll', f'/implib:{key}.imp.lib', f'/map:{key}.map', *objs, force=force)
    if miss: print(f'{key}: DIAGNOSIS, {len(miss)} functions or variables have no source yet:', *miss)
    return d / f'{key}.dll'


def rich(data):
    """Rich header: (tool, build, count)"""
    i = data.find(b'Rich'); k = struct.unpack_from('<I', data, i + 4)[0]; out = []; i -= 8
    while True:
        a, b = (x ^ k for x in struct.unpack_from('<II', data, i)); i -= 8
        if a == 0x536e6144: return out[::-1]
        if a or b: out.append((a >> 16, a & 0xffff, b))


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
    (x, y), m = [' '.join(f'{p}:{q}x{n}' for p, q, n in rich(z)) for z in (a, b)], Module(path, key); print('  Rich header', 'same' if x == y else f'{x}\n        built {y}')
    (x, y) = [[i[1] for _, i in sorted(q.imports.items())] for q in (mod(key), m)]; print('  imports', 'same' if x == y else f'{len(x)}, built {len(y)}, missing {sorted(set(x) - set(y))}, extra {sorted(set(y) - set(x))}')
    if v:
        runs = []
        for i in diff:
            if runs and i - runs[-1][1] < 8: runs[-1][1] = i
            else: runs.append([i, i])
        for lo, hi in runs[:40]: print(f'   {lo:#x}: {a[lo:hi + 1][:24].hex()} | {b[lo:hi + 1][:24].hex()}')
    return bool(diff) or len(a) != len(b)


def main(a):
    over = a.pop(a.index('--overlay') + 1) if '--overlay' in a else None; v = '-v' in a; force = '--force' in a
    ks = [x for x in a if x[0] != '-'] or [k for k in DLLS if DLLS[k].get('complete')]
    return int(any([compare(k, link(k, force, over), v) for k in ks]))


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
