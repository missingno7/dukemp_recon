"""Packs what the three builds made into the files of a release.  python -I port/tools/release.py VERSION OUT --windows DIR --linux DIR --apk FILE --sdl-licence FILE --xiph DIR --mingw DIR [--legacy-apk FILE] [--built DIR] [--key DIR]

DIR: the folder with dukemp.exe and SDL3.dll, or dukemp and libSDL3.so.0. The programs are stripped, get no console window, and no text in them may name a folder of this computer.
--built: the artifacts of .github/workflows/port.yml, as `gh run download' leaves them; the program for Linux x86-64 can come from there, too.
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
ARM = '''1. Install or unpack the game, for example the GOG installer with innoextract, and put the whole folder "{folder}" into the folder with prism3d.ini and the folder "duke".
2. Start ./dukemp in it. dukemp.png is the icon, for a shortcut of your own.

EXPERIMENTAL: this program was started without the game on an ARM64 server only. Nobody has played it yet.
'''
MAC = '''1. Unpack the game, for example the GOG installer with innoextract (Homebrew has it), and put the whole folder "{folder}" into the folder with prism3d.ini and the folder "duke".
2. The program is not signed with a key that Apple knows. Allow it once in a terminal:  xattr -dr com.apple.quarantine {folder}
3. Start ./dukemp in it.

EXPERIMENTAL: this program was started without the game on a Mac at GitHub only. Nobody has played it yet.
'''
HANDHELD = '''1. Unpack this into the folder "ports" of the device: the script "Duke Nukem Manhattan Project.sh" and the folder "dukemp" beside it.
2. Copy prism3d.ini and the folders "sys" and "duke" of the installed game into dukemp/gamedata.

It needs PortMaster and an ARM64 system with glibc 2.31 or newer. It does not come from the PortMaster project, so please do not report problems there.
EXPERIMENTAL: nobody has started it on a handheld yet.
'''
SWITCH = '''For consoles that run homebrew only.
1. Copy the installed game into sdmc:/switch/dukemp, so that prism3d.ini and the folder "duke" are in it, and put dukemp.nro there.
2. Start the homebrew menu through a game, not through the album: only then the program gets all of the memory.

EXPERIMENTAL: this only compiles. Nobody has started it on a console yet, and it may not work at all.
'''
BAD = re.compile(rb'(?i)[a-z]:[\\/]+(?:prog|users)\b|/home/|/mnt/[a-z]/|\\users\\')


def licences(a, linux, more={}):
    text = lambda p: Path(p).read_text(encoding='utf8', errors='replace').strip()
    parts = [('SDL 3', text(a.sdl_licence)), ('libogg 1.1.3, Xiph.Org Foundation', text(a.xiph / 'libogg-1.1.3/COPYING')), ('libvorbis 1.2.0, Xiph.Org Foundation', text(a.xiph / 'libvorbis-1.2.0/COPYING'))]
    if not linux: parts += [('MinGW-w64 runtime', text(a.mingw / 'crt/COPYING.MinGW-w64-runtime.txt')), ('winpthreads', text(a.mingw / 'libwinpthread/COPYING'))]
    parts.append(('Runtime libraries of GCC', 'libgcc and libstdc++ or libsupc++, GNU GPL version 3 with the GCC Runtime Library Exception 3.1, which allows programs under any terms to contain them.\nhttps://www.gnu.org/licenses/gcc-exception-3.1.html'))
    parts += more.items()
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


def tar(path, folder, files, programs):
    """files: name -> bytes. All of it belongs to nobody and lies in one folder, or in none"""
    with tarfile.open(path, 'w:gz', compresslevel=9) as t:
        for n, b in files.items():
            i = tarfile.TarInfo(f'{folder}/{n}' if folder else n); i.size = len(b); i.mtime = int(time.time()); i.mode = 0o755 if n in programs else 0o644; t.addfile(i, io.BytesIO(b))


def untar(path):
    with tarfile.open(path) as t: return {re.sub(r'^\./', '', i.name): t.extractfile(i).read() for i in t.getmembers() if i.isfile()}


def built(a, made):
    """What GitHub has built. Every text that names a folder is one of the machine there"""
    where, plain = 'the folder of the program', lambda d: {n.split('/', 1)[1]: b for n, b in d.items()}
    def notes(how, needs, more={}, where=where): return {'README.txt': README.format(version=a.version, how=how, where=where, needs=needs).encode(), 'THIRD-PARTY.txt': licences(a, True, more).encode()}
    folder = f'dukemp-{a.version}-linux-arm64'; f = plain(untar(a.built / 'dukemp-linux-aarch64/dukemp-linux-aarch64.tar.gz'))
    tar(a.out / f'{folder}.tar.gz', folder, {**f, **notes(ARM.format(folder=folder), 'Needs a 64-bit ARM system with glibc 2.31 or newer, for example Raspberry Pi OS of 2021 or later, and OpenGL ES 2.0.\n')}, {'dukemp'}); made.append(f'{folder}.tar.gz')
    folder = f'dukemp-{a.version}-macos-arm64'; f = plain(untar(a.built / 'dukemp-macos-arm64/dukemp-macos-arm64.tar.gz'))
    tar(a.out / f'{folder}.tar.gz', folder, {**f, **notes(MAC.format(folder=folder), 'Needs macOS 11 or newer on Apple Silicon.\n')}, {'dukemp'}); made.append(f'{folder}.tar.gz')
    n = f'dukemp-{a.version}-portmaster-arm64.zip'; f = untar(a.built / 'dukemp-linux-aarch64/dukemp-portmaster.tar.gz'); f.update({f'dukemp/{k}': b for k, b in notes(HANDHELD, 'Needs OpenGL ES 2.0.\n', where='the folder "dukemp"').items()}); f['dukemp/gamedata/put the game here.txt'] = b'prism3d.ini, sys and duke\n'
    with zipfile.ZipFile(a.out / n, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for k, b in f.items():
            i = zipfile.ZipInfo(k, time.localtime()[:6]); i.compress_type = zipfile.ZIP_DEFLATED; i.create_system = 3; i.external_attr = (0o100755 if k.endswith('.sh') or k == 'dukemp/dukemp' else 0o100644) << 16; z.writestr(i, b)
    made.append(n); n = f'dukemp-{a.version}-switch-homebrew.zip'; d = a.built / 'dukemp-switch'; more = {f'Nintendo Switch: {p.relative_to(d / "licences").as_posix()}': p.read_text(encoding='utf8', errors='replace').strip() for p in sorted((d / 'licences').rglob('*')) if p.is_file()}
    if not more: raise SystemExit('no licences of the libraries for the Switch')
    with zipfile.ZipFile(a.out / n, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for k, b in {'dukemp.nro': (d / 'dukemp.nro').read_bytes(), **notes(SWITCH, '', more)}.items(): z.writestr(f'dukemp/{k}', b)
    made.append(n)
    for cpu, name in (('x86_64', 'x64'), ('aarch64', 'arm64')):
        n = f'dukemp-{a.version}-linux-{name}.AppImage'; (a.out / n).write_bytes((a.built / f'dukemp-linux-{cpu}/dukemp-{cpu}.AppImage').read_bytes()); made.append(n)


def main():
    p = argparse.ArgumentParser(); p.add_argument('version'); p.add_argument('out', type=Path); p.add_argument('--strip', default='C:/msys64/mingw64/bin/strip.exe')
    for n in ('windows', 'linux', 'apk', 'sdl-licence', 'xiph', 'mingw'): p.add_argument('--' + n, type=Path, required=True)
    p.add_argument('--legacy-apk', type=Path); p.add_argument('--built', type=Path); p.add_argument('--key', type=Path); a = p.parse_args(); a.out.mkdir(parents=True, exist_ok=False); made = []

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
             'README.txt': README.format(version=a.version, how=LINUX.format(folder=folder), where='the folder of the program', needs='Needs 64-bit x86, glibc 2.31 or newer (Ubuntu 20.04, Debian 11, SteamOS) and OpenGL 3.3 or OpenGL ES 2.0.\n').encode()}
    if b'.debug_info' in files['dukemp']: raise SystemExit('dukemp for Linux is not stripped')
    tar(a.out / f'{folder}.tar.gz', folder, files, {'dukemp'}); made.append(f'{folder}.tar.gz')
    if a.built: built(a, made)

    for name, apk in ((f'dukemp-{a.version}-android.apk', a.apk), (f'dukemp-{a.version}-android5-armv7.apk', a.legacy_apk)):
        if not apk: continue
        sign(apk, a.out / name, a.key); b = (a.out / name).read_bytes()
        with zipfile.ZipFile(io.BytesIO(b)) as z:
            for n in z.namelist():
                clean(n, z.read(n))
                if n.endswith('.zipfs'): raise SystemExit(f'{n}: data of the game')
        made.append(name)
    (a.out / 'THIRD-PARTY.txt').write_bytes(licences(a, False, {'Start of the AppImages': 'type2-runtime of the AppImage project, MIT licence, with squashfuse (BSD), libfuse (GNU LGPL 2.1), zstd (BSD), zlib and musl (MIT) in it. Texts and sources:\nhttps://github.com/AppImage/type2-runtime'} if a.built else {}).encode())
    lines = [f'{hashlib.sha256((a.out / n).read_bytes()).hexdigest()}  {n}' for n in made]; (a.out / 'SHA256SUMS.txt').write_text('\n'.join(lines) + '\n', newline='\n')
    print('\n'.join(f'{(a.out / n).stat().st_size:>10,}  {n}' for n in made)); print('\n'.join(lines))


main()
