"""Compile every unit of the port in syntax-only mode with a 64-bit compiler and classify what it says.

  python -I port/tools/survey.py [--raw] [--target android|armv7|mingw|mingw32] [--show CLASS] [--module M] [--casts]
  --raw     only src/ of the game, without port/include: what the unmodified source costs before the port layer (this is the survey of docs/SURVEY.md)
  --casts   also the harmless casts of port/pointer_casts.txt
Exit code 1 when something is left.
"""
import argparse, collections, json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
NDK = Path(os.environ.get('ANDROID_NDK') or os.environ['LOCALAPPDATA'] + '/Android/Sdk/ndk/28.2.13676358')
CLANG = NDK / 'toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe'
TARGET = {'android': ['--target=aarch64-linux-android21'], 'armv7': ['--target=armv7a-linux-androideabi21'], 'mingw32': ['--target=i686-w64-mingw32', '--sysroot=C:/msys64/mingw32'], 'mingw': ['--target=x86_64-w64-mingw32', '--sysroot=C:/msys64/mingw64']}
RULES = [
 ('missing system header', r"file not found"),
 ('assembler', r'asm|unknown register name|__asm|instruction'),
 ('pointer size: cast loses bits', r'loses information|smaller integer type|cast to .* from smaller|shorten|void-pointer-to|pointer-to-int|int-to-pointer|to .*\*.* from smaller'),
 ('pointer size: static check', r'static.?assert|array with a negative size|negative size'),
 ('for scope', r'use of undeclared identifier \'[ijknxyabcpstlmv][0-9]?\''),
 ('Windows name', r"(unknown type name|undeclared identifier|no type named) '(HWND|HMODULE|HINSTANCE|DWORD|BOOL|WORD|BYTE|LPARAM|WPARAM|UINT|HANDLE|LPVOID|LONG|LRESULT|SOCKET|HDC|HGLRC|LARGE_INTEGER|FARPROC|RECT|MSG|[A-Z][A-Za-z]+|[A-Z_0-9]+)'"),
]


def replaced(): return {l.split()[0] for l in (ROOT / 'port/replaced.txt').read_text().splitlines() if l and l[0] != '#'}


def units(module=None, port=False):
    """{module: [path relative to the root]}, C++ only, from config/link.json"""
    d = json.loads((ROOT / 'config/link.json').read_text()); r = {}; gone = replaced()
    for m, c in d.items():
        if isinstance(c, dict) and (not module or m == module): r[m] = [x for x in c['objects'] if x and x.endswith('.cpp') and not (port and x in gone)]
    return r


def port_units(module=None):
    """{module: [path]} of everything that the port compiles into one program: src/, port/platform, port/engine, granny.dll; tools/modules.py gives CMake the same list"""
    r = {}
    for l in subprocess.run([sys.executable, '-I', str(ROOT / 'port/tools/modules.py'), 'units'], capture_output=True, text=True, check=True).stdout.split():
        m, u = l.split(';')
        if not module or m == module: r.setdefault(m, []).append(u)
    return r


PORT = ['-nostdinc++', '-ivfsoverlay', 'build/run/overlay/overlay.yaml', '-Iport/include', '-Iport/platform', '-include', 'port/include/prelude.h']


def command(target, extra, raw=False):
    """syntax check of one unit; the CMake build has the same options"""
    return [str(CLANG), *([] if raw else [*PORT[:4], *(['-Iport/include/posix'] if target in ('android', 'armv7') else []), *PORT[4:]]), *TARGET[target], '-fsyntax-only', '-std=gnu++98', '-fms-extensions', '-ferror-limit=0', '-Wno-everything',
            *('-Werror=' + x for x in ('int-to-pointer-cast', 'void-pointer-to-int-cast', 'pointer-to-int-cast', 'int-to-void-pointer-cast', 'void-pointer-to-enum-cast')), '-fno-caret-diagnostics', '-Isrc', '-Isrc/include', *extra]


def command_for(u, target='android', extra=()):
    """command() for this unit of port_units(); the C files of Bink are compiled as in port/CMakeLists.txt, without the prelude"""
    c = command(target, list(extra))
    if u.endswith('.c'): i = c.index('-include'); c = ['-std=gnu89' if x == '-std=gnu++98' else x for x in c[:i] + c[i + 2:] if x != '-nostdinc++'] + ['-x', 'c']
    return [*c, u]


def known_casts():
    r, f = set(), ''
    for l in (ROOT / 'port/pointer_casts.txt').read_text(encoding='latin1').splitlines():
        if l.startswith('src/'): f = l.split()[0]
        elif l.startswith('\t'): r.add((f, l.strip()))
    return r


def line(f, n):
    p = ROOT / 'build/run/overlay/files' / f; p = p if p.exists() else ROOT / f
    return ' '.join(p.read_text(encoding='latin1').split('\n')[n - 1].split())


def run(u, a):
    r = subprocess.run([*command(a.target, a.extra, True), u] if a.raw else command_for(u, a.target, a.extra), cwd=ROOT, capture_output=True, text=True, errors='replace'); out = []
    for l in r.stderr.splitlines():
        m = re.match(r'(.+?):(\d+):(\d+): (?:fatal )?error: (.*)', l)
        if m: out.append((m[1].replace('\\', '/'), int(m[2]), m[4]))
    return u, out


def kind(t):
    for k, r in RULES:
        if re.search(r, t): return k
    return 'dialect: ' + re.sub(r"'[^']*'", "'..'", t)[:70]


def main():
    p = argparse.ArgumentParser(); p.add_argument('--raw', action='store_true'); p.add_argument('--target', default='android'); p.add_argument('--casts', action='store_true'); p.add_argument('--show'); p.add_argument('--module'); p.add_argument('--list', action='store_true'); p.add_argument('extra', nargs='*')
    a = p.parse_args(); casts = set() if a.raw or a.casts else known_casts(); us = units(a.module) if a.raw else port_units(a.module); bad = collections.Counter(); n = collections.Counter(); seen = {}
    with ThreadPoolExecutor(6) as ex:
        for m, l in us.items():
            for u, e in ex.map(lambda x: run(x, a), l):
                e = [x for x in e if not (casts and 'cast' in x[2] and (x[0], line(x[0], x[1])) in casts)]; n[m] += 1; bad[m] += bool(e)
                for f, ln, t in e: seen.setdefault((f, ln, t), set()).add(u)
    for m in n: print(f'{m:10} {n[m] - bad[m]:4} of {n[m]:4} units compile')
    print('total', sum(n.values()) - sum(bad.values()), 'of', sum(n.values())); c = collections.defaultdict(list)
    for (f, ln, t), u in seen.items(): c[kind(t)].append((f, ln, t, len(u)))
    print('\nplaces units-lines class')
    for k, v in sorted(c.items(), key=lambda x: -len(x[1])): print(f'{len(v):6} {len({(f, l) for f, l, _, _ in v}):6} {k}')
    if a.show is not None:
        for k, v in c.items():
            if a.show in k:
                for f, ln, t, u in v: print(f'{f}:{ln}: {t}  [{u}]')
    sys.exit(bool(seen))


if __name__ == '__main__': main()
