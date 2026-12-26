"""The modules of the original (one exe, DLLs) as groups of objects in one program.

  python -I port/tools/modules.py units                        lines "module;unit" for CMake: config/link.json without the units of port/replaced.txt, with their replacements;
                                                                then granny.dll: config/units_granny.json in the order of the addresses, and the drafts of port/drafts.json that are units
  python -I port/tools/modules.py isolate MODULE OUT.a TOOLS [LIB.a ...] < list of objects      see below
  python -I port/tools/modules.py table OUT.cpp MODULE.a...    the table of names for port/engine/modules.cpp

isolate: every name that the objects of MODULE define gets the ending .MODULE, so that modules cannot see each other's functions, inline functions and operator new: in the
original each DLL has its own. Names that remain open come from p3shared, which keeps its names, from SDL and the C library, or from a module in LIB (NEEDS: pmd for duke_base, granny for skmod).
The addresses of static constructors move from .init_array/.ctors (Apple: __mod_init_func) to a section ctor_MODULE; port_open_module runs them when the original would load the DLL, and before that those of the module it NEEDS.
TOOLS: folder with llvm-nm, llvm-ar and llvm-objcopy (Android), or with nm, ar and objcopy of MinGW.
"""
import json, os, re, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
FILE = {'loaders': 'sys/loaders', 'gl': 'sys/gl', 'ds8': 'sys/ds8', 'input': 'sys/input', 'psm': 'sys/psm', 'pmd': 'sys/pmd', 'skmod': 'sys/skmod', 'client': 'sys/client', 'duke_base': 'duke/sys/duke_base', 'prism3d': '', 'p3shared': 'p3shared', 'granny': 'granny'}
NEEDS = {'duke_base': 'pmd', 'skmod': 'granny'}  # linked with the import library of the other; the same in port/CMakeLists.txt
EXTRA = {'prism3d': ['port/engine/window.cpp', 'port/engine/touch.cpp', 'port/engine/check.cpp'], 'granny': ['port/granny/bink_assembler.c', 'port/granny/win32.cpp']}

HEAD = """#ifdef _WIN32
#define CTOR_SECTION(x) __attribute__((section(x), used)) static
#define FIRST(m) (&a_##m + 1)
#define LAST(m) (&z_##m)
#elif defined(__APPLE__)  // the linker makes the two names for every section
#define CTOR_SECTION(x) [[maybe_unused]] static
#define CTOR_ENTRY(m) __attribute__((section("__DATA,ctor_" #m), used)) static port_constructor_t e_##m = 0; \
	extern port_constructor_t f_##m[] __asm__("section$start$__DATA$ctor_" #m); extern port_constructor_t l_##m[] __asm__("section$end$__DATA$ctor_" #m);
#define FIRST(m) f_##m
#define LAST(m) l_##m
#else  // the linker makes the two names for a section whose name is a word of C
#define CTOR_SECTION(x) [[maybe_unused]] static
#define CTOR_ENTRY(m) __attribute__((section("ctor_" #m), used, retain)) static port_constructor_t e_##m = 0;  // so that every module has the section
#define FIRST(m) __start_ctor_##m
#define LAST(m) __stop_ctor_##m
#endif"""


def units():
    new = {l.split()[0]: l.split()[1] for l in (ROOT / 'port/replaced.txt').read_text().splitlines() if l and l[0] != '#'}
    for m, c in json.loads((ROOT / 'config/link.json').read_text()).items():
        if not isinstance(c, dict): continue
        l = []
        for u in c['objects']:
            if not u or not u.endswith('.cpp'): continue
            u = new.get(u, u)
            if u != '-' and u not in l and (ROOT / u).exists(): l.append(u)
        for u in l + [x for x in EXTRA.get(m, []) if x not in l]: print(f'{m};{u}')
    address = lambda u: int(re.search(r'0x([0-9a-f]+)', (ROOT / u).read_text(encoding='latin1'))[1], 16)  # the first line of a unit has it; the order of the static constructors
    l = sorted((u['src'] for u in json.loads((ROOT / 'config/units_granny.json').read_text())['units'] if u['src'] not in new), key=address)
    l += [d['whole'] for d in json.loads((ROOT / 'port/drafts.json').read_text()) if 'whole' in d]
    for u in l + EXTRA['granny']: print(f'granny;{u}')


def tool(d, n):
    for p in (Path(d) / f'llvm-{n}.exe', Path(d) / f'llvm-{n}', Path(d) / f'{n}.exe', Path(d) / n):
        if p.exists(): return str(p)
    raise SystemExit(f'no {n} in {d}')


def names(nm, files):
    d, u = set(), set()
    for i in range(0, len(files), 100):
        for l in subprocess.run([nm, '-g', *files[i:i + 100]], capture_output=True, text=True, check=True).stdout.splitlines():
            m = re.match(r'(?:[0-9a-f]+)? *([A-Za-z]) (\S+)$', l)
            if m: (u if m[1] in 'Uw' else d).add(m[2])
    return d, u - d


def apple(path): return open(path, 'rb').read(4) == b'\xcf\xfa\xed\xfe'


def move_constructors(path, m):
    """Mach-O: gives the section __mod_init_func of an object file another name and makes it plain data; llvm-objcopy cannot do that there"""
    b = bytearray(Path(path).read_bytes()); count = struct.unpack_from('<I', b, 16)[0]; at = 32; name = f'ctor_{m}'.encode(); assert len(name) <= 16
    for _ in range(count):
        cmd, size = struct.unpack_from('<II', b, at)
        if cmd == 0x19:  # LC_SEGMENT_64, in an object file one with all sections of 80 bytes
            for s in range(at + 72, at + 72 + 80 * struct.unpack_from('<I', b, at + 64)[0], 80):
                if b[s:s + 16].rstrip(b'\0') == b'__mod_init_func':
                    b[s:s + 32] = name.ljust(16, b'\0') + b'__DATA'.ljust(16, b'\0'); struct.pack_into('<I', b, s + 64, 0x10000000)  # S_REGULAR, S_ATTR_NO_DEAD_STRIP
        at += size
    Path(path).write_bytes(b)


def isolate(m, out, tools, libs):
    objs = sys.stdin.read().split(); out = Path(out); d, u = names(tool(tools, 'nm'), objs); work = out.with_suffix('.dir'); work.mkdir(parents=True, exist_ok=True)
    ren = {} if m == 'p3shared' else {x: f'{x}.{m}' for x in d if x not in ('main', '_main')}  # main: port/tests/granny_dump.cpp
    for l in libs:
        k = Path(l).stem
        have = names(tool(tools, 'nm'), [l])[0]; ren.update({x: f'{x}.{k}' for x in u if f'{x}.{k}' in have})
    r = work / 'names.txt'; t = ''.join(f'{a} {b}\n' for a, b in sorted(ren.items())); same = r.exists() and r.read_text() == t
    if not same: r.write_text(t)
    mac = apple(objs[0]); cmd = [tool(tools, 'objcopy'), f'--redefine-syms={r}']
    if not mac: cmd += ['--rename-section', f'.init_array=ctor_{m}', '--rename-section', f'.ctors=ctor_{m}$m', '--remove-section', '.drectve']
    def one(x):
        i, o = x; n = work / f'{i:03}_{Path(o).name}'
        if not (same and n.exists() and n.stat().st_mtime > max(os.stat(o).st_mtime, os.stat(__file__).st_mtime)): 
            subprocess.run([*cmd, o, str(n)], check=True)
            if mac: move_constructors(n, m)
        return str(n)
    with ThreadPoolExecutor(6) as ex: new = list(ex.map(one, enumerate(objs)))
    out.unlink(missing_ok=True)
    for i in range(0, len(new), 100): subprocess.run([tool(tools, 'ar'), 'qcS', str(out), *new[i:i + 100]], check=True)
    subprocess.run([tool(tools, 'ar'), 's', str(out)], check=True)


def table(out, tools, libs):
    # 32-bit Windows and Apple put _ in front of the names of C; asm names are given as the object file has them
    under = '_' if any('_DLL_register' + e in names(tool(tools, 'nm'), libs)[0] for e in ('.' + Path(l).stem for l in libs)) else ''
    want = set()
    for p in [*(ROOT / 'src').rglob('*.cpp'), *(ROOT / 'port').rglob('*.cpp')]: want.update(re.findall(r'GetProcAddress\([^;]*?, "(\w+)"\)', p.read_text(encoding='latin1')))
    s = ['// Generated by port/tools/modules.py: the names that modules look up in each other.', '#include "modules.h"', HEAD]; e = []
    for l in libs:
        m = Path(l).stem; have = names(tool(tools, 'nm'), [l])[0]; end = '' if m == 'p3shared' else '.' + m; l = sorted(n for n in want if under + n + end in have)
        s += [f'extern char s_{m}_{n} __asm__("{under}{n}{end}");' for n in l]
        s += [f'static const port_symbol_t t_{m}[] = {{', *(f'\t{{ "{n}", &s_{m}_{n} }},' for n in l), '\t{ 0, 0 }', '};']
        # the ends of the section with the constructors; the linker sorts what follows the $
        s += [f'CTOR_SECTION("ctor_{m}$a") port_constructor_t a_{m} = 0;', f'CTOR_SECTION("ctor_{m}$z") port_constructor_t z_{m} = 0;', '#ifndef _WIN32', '#ifndef __APPLE__', f'extern "C" port_constructor_t __start_ctor_{m}[], __stop_ctor_{m}[];', '#endif', f'CTOR_ENTRY({m})', '#endif']
        e.append(f'\t{{ "{FILE[m]}", t_{m}, FIRST({m}), LAST({m}), {json.dumps(FILE[NEEDS[m]]) if m in NEEDS else 0}, false }},')
    s += ['port_module_t port_modules[] = {', *e, '\t{ 0, 0, 0, 0, 0, false }', '};', '']
    Path(out).write_text('\n'.join(s), newline='\n')


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[0] == 'units': units()
    elif a[0] == 'isolate': isolate(a[1], a[2], a[3], a[4:])
    else: table(a[1], a[2], a[3:])
