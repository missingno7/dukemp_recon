# Platforms

As of 2026-12-26. "Runs" means that the automatic checks passed on that system or on an emulator of it. "Compiles" says nothing about running. Nothing here was tried on a real device unless it says so.

| Target | Compiles | Links | Runs | State |
|---|---|---|---|---|
| Windows x86-64 | yes | yes | yes | released |
| Linux x86-64 | yes | yes | yes (WSL, Ubuntu 26.04; program built against Ubuntu 22.04) | released |
| Android 10+, arm64-v8a and x86_64 | yes | yes | yes: x86_64 in the emulator (Android 16), arm64-v8a on a Samsung S24 Ultra (version 0.2) | released |
| Windows x86, 32 bits | yes | yes | yes | only a test of the 32-bit code |
| Android 5+, armeabi-v7a (`-Plegacy=true`) | yes | yes | **not run on ARMv7**. The same Java code and native source, built for x86_64 with minSdk 21, passed all checks on Android 16 with a driver of only ES 2.0 | experimental |
| Steam Deck | the program for Linux x86-64 | yes | not tried on a Deck | needs glibc 2.34; the folder for an AppImage starts in WSL |
| Linux ARM64 (Raspberry Pi 4 and 5) | all 626 units | no: needs libraries of an ARM64 system | no | toolchain file is ready |
| PortMaster handhelds (ARM64) | as above | no | no | layout and start script are ready |
| macOS, Apple Silicon | no | no | no | see below |
| Nintendo Switch homebrew | no | no | no | see below; the furthest away |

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

All of these drivers are modern. They hold to the rules of ES 2.0 but have more room and precision than an old GPU. **No real GPU of the ES 2.0 time (Mali-400, Adreno 2xx, PowerVR SGX, VideoCore IV) was tried**, and nothing is known about the speed there.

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

Open: whether an armeabi-v7a program really runs. The emulator image here has only 64 bits.

## Linux ARM64, Raspberry Pi

    cmake -S port -B out -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/toolchain-linux.cmake -DDUKEMP_SDL=<SDL3 for ARM64> -DDUKEMP_XIPH=<folder> -DCMAKE_BUILD_TYPE=RelWithDebInfo

on the device itself, or with `-DDUKEMP_CPU=aarch64 -DDUKEMP_SYSROOT=<system>` on a PC. The 626 units compile for `aarch64-linux-gnu`; that test borrowed the headers of an x86-64 system. Mesa on the Pi has OpenGL 3.1 and ES 3.1:
llvmpipe told to say 3.1 makes the port take ES 3.0 by itself, and with 2.1 and ES 2.0 it takes ES 2.0.
To do: libraries of an ARM64 Ubuntu 22.04 or Debian 12, SDL3 built with them, a Pi or an emulator to run it.

## Steam Deck

The released `tar.gz` should run as it is: added to Steam as a non-Steam game, in the folder of the game. The Deck's controls arrive as a gamepad. `port/linux/pack.sh appdir` makes the folder of an AppImage with a start script that finds the game beside the
AppImage and writes to `dukemp-port` there; it was started in WSL and played the first demo. `pack.sh appimage` puts it into one file and needs `mksquashfs` and the runtime of the AppImage project; that step was not tried.

## PortMaster

`pack.sh portmaster` lays out the port: script, `port.json`, program, `gamedata` for the game. The controls come through SDL's gamepads, so no key mapping is needed. To do: the ARM64 program; a glibc as old as that of the oldest system that it shall run on;
a picture, a README and the checks of the PortMaster project; a device. SDL3 has to have the KMS/DRM driver in it.

## macOS

Can be done, but not without a Mac. What stands in the way, by size:

1. `tools/modules.py` keeps the modules apart with `llvm-objcopy`. For Mach-O that tool renames symbols but not sections (tried with version 19), and there are no `__start_` and `__stop_` symbols. The lists of constructors need another way: the name of the section changed in the object
   file by the script, and `section$start$` symbols of Apple's linker. Names have the leading `_` that the 32-bit Windows build already uses.
2. A toolchain file, and small differences of the C library: `malloc.h`, `malloc_usable_size`, `FILE`.
3. OpenGL is deprecated but there, up to 4.1 core: the 3.3 path should do.
4. An app bundle, signed and notarized by a paid account, or a program that the user has to allow by hand.

## Nintendo Switch homebrew

Technically near: ARM64, an ELF toolchain, 4 GB of memory, Mesa with OpenGL and ES. The blocker is SDL3: its Switch port is only for those under an agreement with Nintendo, and no public one for devkitPro was found; the public package is SDL2.
`platform/sdl_*.cpp` (window, sound, gamepad, files, threads, about all of the port's contact with the system) would need an SDL2 or libnx version. After that: a toolchain file for devkitA64 with newlib, and a start that finds the game on the SD card.
Nothing was built; devkitPro is not installed here. Not worth it before the targets above run.
