"""Packs what the three builds made into the files of a release.  python -I port/tools/release.py VERSION OUT --windows DIR --linux DIR --apk FILE --sdl-licence FILE --xiph DIR --mingw DIR [--key DIR]

DIR: the folder with dukemp.exe and SDL3.dll, or dukemp and libSDL3.so.0. The programs are stripped, get no console window, and no text in them may name a folder of this computer.
The APK gets the key of the releases (sign_apk.py). None of the files has data of the game."""
import argparse, hashlib, io, re, subprocess, sys, tarfile, time, zipfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent)); from sign_apk import sign

README = '''Duke Nukem: Manhattan Project, port {version}

This is the program only. You need the data of your own copy of the game; the GOG version 1.0.1 is the one it was made for and tested with.

{how}
Settings and saved games are kept in {where}, apart from those of the original game. To remove the port, delete its folder.

The picture always has the resolution of your screen. OPTIONS, GRAPHICS: render scale, frame limit, texture filter, and how much more of the world a wide screen shows.
{needs}
Third-party software in this package: see THIRD-PARTY.txt.
'''
WINDOWS = '''1. Copy the whole folder "{folder}" into the folder where the game is installed, the one with prism3d.ini and the folder "duke".
2. Start dukemp.exe in it.

The program is not signed, so Windows may ask before the first start.
'''
LINUX = '''1. Install or unpack the game, for example the GOG installer with innoextract, and put the whole folder "{folder}" into the folder with prism3d.ini and the folder "duke".
2. Start ./dukemp in it. dukemp.png is the icon, for a shortcut of your own.
'''
BAD = re.compile(rb'(?i)[a-z]:[\\/]+(?:prog|users)\b|/home/|/mnt/[a-z]/|\\users\\')


def licences(a, linux):
    text = lambda p: Path(p).read_text(encoding='utf8', errors='replace').strip()
    parts = [('SDL 3', text(a.sdl_licence)), ('libogg 1.1.3, Xiph.Org Foundation', text(a.xiph / 'libogg-1.1.3/COPYING')), ('libvorbis 1.2.0, Xiph.Org Foundation', text(a.xiph / 'libvorbis-1.2.0/COPYING'))]
    if not linux: parts += [('MinGW-w64 runtime', text(a.mingw / 'crt/COPYING.MinGW-w64-runtime.txt')), ('winpthreads', text(a.mingw / 'libwinpthread/COPYING'))]
    parts.append(('Runtime libraries of GCC', 'libgcc and libstdc++ or libsupc++, GNU GPL version 3 with the GCC Runtime Library Exception 3.1, which allows programs under any terms to contain them.\nhttps://www.gnu.org/licenses/gcc-exception-3.1.html'))
    return '\n\n'.join(f'{"=" * 100}\n{n}\n{"=" * 100}\n\n{t}' for n, t in parts) + '\n'


def no_console(b):
    """Subsystem of a PE32+ program: 3 console -> 2 windows"""
    b = bytearray(b); pe = int.from_bytes(b[0x3c:0x40], 'little')
    assert b[pe:pe + 4] == b'PE\0\0' and int.from_bytes(b[pe + 24:pe + 26], 'little') == 0x20b and b[pe + 92] in (2, 3)
    b[pe + 92] = 2; b[pe + 88:pe + 92] = b'\0\0\0\0'  # no checksum, as the linker of GCC would have to make it again
    return bytes(b)


def clean(name, b):
    found = sorted({m[0] for m in BAD.finditer(b)})
    if found: raise SystemExit(f'{name} names folders of this computer: {found[:5]}')
    return b


def main():
    p = argparse.ArgumentParser(); p.add_argument('version'); p.add_argument('out', type=Path); p.add_argument('--strip', default='C:/msys64/mingw64/bin/strip.exe')
    for n in ('windows', 'linux', 'apk', 'sdl-licence', 'xiph', 'mingw'): p.add_argument('--' + n, type=Path, required=True)
    p.add_argument('--legacy-apk', type=Path); p.add_argument('--key', type=Path); a = p.parse_args(); a.out.mkdir(parents=True, exist_ok=False); made = []

    folder = f'dukemp-{a.version}-windows-x64'; exe = a.out / 'dukemp.tmp'; subprocess.run([a.strip, '-p', '-o', exe, a.windows / 'dukemp.exe'], check=True)
    dll = a.out / 'sdl.tmp'; subprocess.run([a.strip, '-p', '--strip-unneeded', '-o', dll, a.windows / 'SDL3.dll'], check=True)
    files = {'dukemp.exe': clean('dukemp.exe', no_console(exe.read_bytes())), 'SDL3.dll': clean('SDL3.dll', dll.read_bytes()), 'THIRD-PARTY.txt': licences(a, False).replace('\n', '\r\n').encode(),
             'README.txt': README.format(version=a.version, how=WINDOWS.format(folder=folder), where='the folder of the program', needs='Needs 64-bit Windows 10 or newer and OpenGL 3.3.\n').replace('\n', '\r\n').encode()}
    exe.unlink(); dll.unlink()
    with zipfile.ZipFile(a.out / f'{folder}.zip', 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for n, b in files.items(): z.writestr(f'{folder}/{n}', b)
    made.append(f'{folder}.zip')

    folder = f'dukemp-{a.version}-linux-x64'     # stripped already by the build in Linux: the strip for Windows does not know these files
    files = {'dukemp': clean('dukemp', (a.linux / 'dukemp').read_bytes()), 'libSDL3.so.0': clean('libSDL3.so.0', (a.linux / 'libSDL3.so.0').read_bytes()), 'dukemp.png': (a.linux / 'dukemp.png').read_bytes(), 'THIRD-PARTY.txt': licences(a, True).encode(),
             'README.txt': README.format(version=a.version, how=LINUX.format(folder=folder), where='the folder of the program', needs='Needs 64-bit x86, glibc 2.34 or newer (Ubuntu 22.04, Debian 12, Fedora 35) and OpenGL 3.3 or OpenGL ES 2.0.\n').encode()}
    if b'.debug_info' in files['dukemp']: raise SystemExit('dukemp for Linux is not stripped')
    with tarfile.open(a.out / f'{folder}.tar.gz', 'w:gz', compresslevel=9) as t:
        for n, b in files.items():
            i = tarfile.TarInfo(f'{folder}/{n}'); i.size = len(b); i.mtime = int(time.time()); i.mode = 0o755 if n == 'dukemp' else 0o644; t.addfile(i, io.BytesIO(b))
    made.append(f'{folder}.tar.gz')

    for name, apk in ((f'dukemp-{a.version}-android.apk', a.apk), (f'dukemp-{a.version}-android5-armv7.apk', a.legacy_apk)):
        if not apk: continue
        sign(apk, a.out / name, a.key); b = (a.out / name).read_bytes()
        with zipfile.ZipFile(io.BytesIO(b)) as z:
            for n in z.namelist():
                clean(n, z.read(n))
                if n.endswith('.zipfs'): raise SystemExit(f'{n}: data of the game')
        made.append(name)
    (a.out / 'THIRD-PARTY.txt').write_bytes(licences(a, False).encode())
    lines = [f'{hashlib.sha256((a.out / n).read_bytes()).hexdigest()}  {n}' for n in made]; (a.out / 'SHA256SUMS.txt').write_text('\n'.join(lines) + '\n', newline='\n')
    print('\n'.join(f'{(a.out / n).stat().st_size:>10,}  {n}' for n in made)); print('\n'.join(lines))


main()
