# Platforms

As of 2026-12-26. "Runs" means that the automatic checks passed on that system or on an emulator of it. "Compiles" says nothing about running. Nothing here was tried on a real device unless it says so.

| Target | Built | Runs | State |
|---|---|---|---|
| Windows x86-64 | here | yes, with the game: all checks, the campaign to the credits | released |
| Linux x86-64, `tar.gz` and AppImage | GitHub, Debian 11 | yes, with the game (WSL, Ubuntu 26.04). Not tried on a Steam Deck | released |
| Android 10+, arm64-v8a and x86_64 | here | yes: x86_64 in the emulator (Android 16), arm64-v8a on a Samsung S24 Ultra (version 0.2) | released |
| Android 5+, armeabi-v7a (`-Plegacy=true`) | here | yes, on a **real tablet**: Samsung Galaxy Tab A of 2016 (Android 8.1, Mali-T830, 2 GB). All checks but the choice of the folder at the first start; 53 to 60 frames in a second at 1920x1200 | released since 0.2.1 |
| Windows x86, 32 bits | here | yes | only a test of the 32-bit code |
| Linux ARM64 (Raspberry Pi 4 and 5), `tar.gz` and AppImage | GitHub, on ARM64 | started without the game there. Not played, no Pi yet | released as experimental |
| PortMaster handhelds (ARM64) | the same program | not on a handheld | released as experimental |
| macOS 11+, Apple Silicon | GitHub, on a Mac | started without the game there (OpenGL 4.1 of Apple). Not played | released as experimental |
| Nintendo Switch homebrew | GitHub, devkitPro | **never started anywhere** | released as experimental |

"Started without the game": `port/tests/empty.py`, all modules, classes, OpenGL and sound. It shows that a build is sound, not that the game can be played.

## Which OpenGL

The system no longer decides. `platform/sdl_window.cpp` asks the driver for OpenGL 3.3 core (not on Android), then OpenGL ES 3.0, then ES 2.0, and takes the first that it gives; `render.cpp` is one renderer for all three.
`DUKEMP_GL=core`, `es3` or `es2` allows only that one, on every system; with `es2` the renderer keeps to ES 2.0 even if the driver gives a newer context. `prism3d.log` says `drawing with OpenGL ...`.

The original asked for less: `src/gl` needs OpenGL 1.1. Two textures at once, clamping to the edge, compressed textures, mip levels from the driver and the other extensions are used where they are there (`extensions_init`), and `Readme.txt` of the game asks for
a card with 8 MB, a Pentium II of 350 MHz and 64 MB of memory. So nothing in the game needs more than ES 2.0. The port asks for more than 1.1 only because it has shaders for the fixed functions, which core profiles and ES since 2.0 do not have.
A path for OpenGL 1.x or ES 1.1 would be a second renderer, and no target needs it: every Android from 5.0 on has ES 2.0.

What was compared, always with the picture of OpenGL 3.3:

| Driver | ES 3.0 | ES 2.0 |
|---|---|---|
| NVIDIA, Windows | the same | at most 2 of 255 |
| ANGLE on Direct3D 11, Windows | almost the same | a context of really 2.0: all 63 levels, 62 of them with less than 0.1% of the numbers off by more than 8; the last has lights that differ between two runs of OpenGL 3.3 too |
| Mesa llvmpipe, Linux | the same | 0.012% off by more than 8 |
| Android emulator | the same as the PC | device of only 2.0: the same as the PC |

All of these drivers are modern. They hold to the rules of ES 2.0 but have more room and precision than an old GPU. **No real GPU of the ES 2.0 time (Mali-400, Adreno 2xx, PowerVR SGX, VideoCore IV) was tried**, and nothing is known about the speed there. On the Mali-T830 the path for ES 2.0 is as fast as that for ES 3.0.

What ES 2.0 does in another way:

- `r_scale` other than 100: the picture is drawn, not copied, to the size of the window, and the depth buffer is cleared instead of copied. A 3D model that is drawn after the 2D layer then stands before all of the world. No difference was seen in the menu and the level that the test draws at 50.
- Depth has 24 bits only with `GL_OES_depth24`, otherwise 16: surfaces far away may flicker.
- Without `highp` in the fragment shader (Mali-400) fog and texture coordinates are less exact.
- Anisotropic filter only where the driver has it, as everywhere.

Textures need no `GL_OES_texture_npot`: the engine rounds their sizes up to powers of two as in 2002, and the buffers of the port have no mip levels and no repeat. Six varyings, 24 of 128 vertex uniforms, 14 of 16 fragment uniforms, 4 texture units: within the least that ES 2.0 promises.

## Android: how old

| Asks for | Least |
|---|---|
| SDL 3.4.16 | API 21 (Android 5.0), armeabi-v7a included |
| NDK 28.2 | API 21 |
| `GameActivity`, `GameFiles` | API 21. Newer things are behind a check of the version: display modes 23, frame rate of the surface 30 |
| graphics | ES 2.0 |

API 29 was only a choice. Below 21 neither SDL3 nor the NDK goes; that would mean SDL2 and an old NDK, and is not worth it.

The older devices get an APK of their own, so the usual one stays as it was: `gradle --offline -p port/android assembleRelease -Plegacy=true` gives armeabi-v7a from API 21. `sign_apk.py` signs it in the ways that Android 5 knows (v1, v2), by the key of the releases.
The game takes 227 MB twice while it is copied, and its memory pool follows the memory of the device as in the original.

## 32 bits

The original has 32 bits, so the port only had to take back what it had assumed itself: offsets of `snd_element_t`, the leading `_` of names, the crash report, the calling convention of OpenGL on Windows.

ARMv7 adds alignment: loads of several registers and of `double` fail at odd addresses even where simple loads work. A build with a check at every access (`tests/sanitize/toolchain-align.cmake`) found 205 places. Two causes were in the allocators
(`bmem.cpp`, `rend_cache.cpp`), the others were tables read straight from files. Now none is left in all levels, demos, menus, saved games, and the checks for weapons, enemies, things and nukes. The changes are in `overlay.json`; `src/` stays as it is.

The emulator of Android 11 (32-bit x86 with a translator for ARMv7) runs it: pictures equal to those of the PC, touch, options, pause, lost context, saved state, end of a level. It found one more fault that no other system showed:
32-bit Android gives memory above 2 GB, and there `mbio_t` read nothing, because the end of a block "of unknown size" (0x7fffffff bytes) lay behind the last address; every level crashed while it was loaded (`overlay.json`).
The variables for the folders are now set through SDL, since the translator keeps an environment of its own for the ARM side. A translator says nothing about alignment, the graphics driver or the speed of a real ARMv7 device.

The Galaxy Tab A does: no fault of alignment, pictures at most 0.06 of 255 away from those of the PC, and 23 frames in a second at first. What the port had made slow, for all systems with OpenGL ES, is in `ARCHITECTURE.md`, "What it costs".
Memory and speed below that tablet are unknown.

## Linux ARM64, Raspberry Pi

    cmake -S port -B out -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/toolchain-linux.cmake -DDUKEMP_SDL=<SDL3 for ARM64> -DDUKEMP_XIPH=<folder> -DCMAKE_BUILD_TYPE=RelWithDebInfo

on the device itself, or with `-DDUKEMP_CPU=aarch64 -DDUKEMP_SYSROOT=<system>` on a PC. The 626 units compile for `aarch64-linux-gnu`; that test borrowed the headers of an x86-64 system. Mesa on the Pi has OpenGL 3.1 and ES 3.1:
llvmpipe told to say 3.1 makes the port take ES 3.0 by itself, and with 2.1 and ES 2.0 it takes ES 2.0.
The workflow builds it natively in Debian 11 (glibc 2.31), with SDL3 made there too, as an archive and as an AppImage. To do: a Pi.

## Steam Deck

The released `tar.gz` should run as it is: added to Steam as a non-Steam game, in the folder of the game. The Deck's controls arrive as a gamepad. `port/linux/pack.sh appdir` makes the folder of an AppImage with a start script that finds the game beside the
AppImage and writes to `dukemp-port` there; it was started in WSL and played the first demo. `pack.sh appimage` puts it into one file and needs `mksquashfs` and the runtime of the AppImage project; the workflow does it for x86-64 and ARM64.

## PortMaster

`pack.sh portmaster` lays out the port: script, `port.json`, program, `gamedata` for the game. The controls come through SDL's gamepads, so no key mapping is needed. To do:
a picture, a README and the checks of the PortMaster project; a device. SDL3 has to have the KMS/DRM driver in it.

## macOS

`toolchain-mac.cmake`, on a Mac with Xcode, CMake, Ninja and Homebrew's `llvm` (for `llvm-objcopy`):

    cmake -S port -B out -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/toolchain-mac.cmake -DDUKEMP_SDL=<SDL3> -DDUKEMP_XIPH=<folder> -DCMAKE_BUILD_TYPE=RelWithDebInfo

What had to change is small: `tools/modules.py` moves the lists of constructors itself, because `llvm-objcopy` cannot rename sections of Mach-O, and takes their ends from Apple's linker (`section$start$`); three differences of the C library; the operator new of the engine is hidden,
so that the libraries of the system keep theirs. OpenGL is deprecated there but goes up to 4.1 core, so the 3.3 path is used. Played as on Linux: the folder `dukemp` lies in the folder of the game.
The program is signed only ad hoc: the user has to allow it (`xattr -dr com.apple.quarantine dukemp`). An app that starts without that needs a paid account at Apple.
GitHub's Mac builds and starts it. Functions with `...` get their arguments in another way than elsewhere; a call through a pointer of the wrong type would show only in the game.

## Nintendo Switch homebrew

SDL's own documentation speaks only of a port under an agreement with Nintendo, but devkitPro has a public one for homebrew: branch `switch-sdl-3.4` of [devkitPro/SDL](https://github.com/devkitPro/SDL), with window, OpenGL ES through Mesa, touch, gamepads and sound. It is not among their packages, so it is built
with the port. With it `platform/sdl_*.cpp` can stay as they are. `toolchain-switch.cmake` lets Clang compile (src/ needs `-fms-extensions` and `-ivfsoverlay`, which the GCC of devkitA64 does not have) against the headers of devkitA64, and that GCC links. The result is `dukemp.nro`, meant for `sdmc:/switch/dukemp/`
inside or beside the files of the game.
The workflow builds it in the container of devkitPro. Nobody has started it. Open: the stack of the main thread, the memory that the homebrew menu leaves (a start through a game gives all of it), and a console. No emulator was looked at.

## Faults that only another platform showed

`duke_base.dll` calls nine functions of `pmd.dll` as if their names were variables with an address in them: the original jumps to an address made of the first bytes of the import stub (0x10de20: `call dword ptr [0x11d92a]`). Only the classes `decal_pmd` and `ui_modelview` do it, and no file of the game uses them,
so nobody ever saw the crash. The linker for ARM64 refused it. The port calls the functions (`overlay.json`); `src/` keeps the fault, because it has to give the original bytes.

## The workflow

`.github/workflows/port.yml` has four builds: Linux x86-64 and ARM64 in Debian 11, macOS, Switch. It is started by hand (`gh workflow run port.yml`), takes every source at a fixed commit (`port/ci/fetch.sh`), and leaves the programs as artifacts of the run (`gh run download`); it releases nothing. `port/tools/release.py --built` packs them. A Mac can take a long time to become free: a job that waited 15 minutes ends as cancelled and has to be started again.
**No file of the game goes there.** `empty.py` writes a few lines of its own in the place of the settings, and with them the engine loads all modules, registers its 273 classes, opens OpenGL and sound, and ends. That shows that a build is sound; the pictures and the game need the files, so `tests/run.py` on a real device.
