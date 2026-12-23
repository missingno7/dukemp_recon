# Building and testing the port

Nothing is downloaded by the build. What it needs is found by these variables; the defaults are the places on the computer where the port was begun.

| What | Version | CMake variable |
|---|---|---|
| Android NDK (its Clang compiles both targets) | 28.2.13676358 | environment `ANDROID_NDK` |
| MSYS2 mingw64: GCC links, binutils | | `DUKEMP_BINUTILS`, `port/toolchain-pc.cmake` |
| SDL3 for MinGW | 3.4.16, `C:/tools/sdl3-3.4.16-mingw` | `port/toolchain-pc.cmake` |
| SDL3 for Android: the official `SDL3-devel-3.4.16-android.zip`, its `.aar` unpacked | `C:/tools/sdl3-3.4.16-android/dl` | `DUKEMP_SDL_ANDROID` |
| Sources of libogg 1.1.3 and libvorbis 1.2.0 (BSD licence of Xiph.Org) | found in `D:/Prog/icytower_rerecon/third_party`, only read | `DUKEMP_XIPH` |
| Python 3, CMake 3.22, Ninja | | |

libvorbis 1.2.0 is old and has known faults with damaged files. The port reads only the files of the game; a newer version in the same folder layout would be better.
None of these third-party files belongs into this repository.

## PC (64-bit Windows)

    cmake -S port -B build/run/pc -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/toolchain-pc.cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo
    ninja -C build/run/pc -j6

The build puts `SDL3.dll` beside `dukemp.exe`. To play: a folder for what the game writes as current folder,
`DUKEMP_DATA` = the folder of the game (only read), then start `dukemp.exe`.

## Android (arm64, Android 10+): library only

    cmake -S port -B build/run/arm64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=<NDK>/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 -DANDROID_STL=none -DDUKEMP_SDL_ANDROID=<folder> -DCMAKE_BUILD_TYPE=RelWithDebInfo

gives `libmain.so`. It links; it has **never run**. The Android project around it does not exist yet.

## Checks

| Command | What it shows |
|---|---|
| `python -I port/tests/run.py` | all below but `levels`; the window stays hidden, nothing is heard |
| `... run.py start` | milestone b: archives mounted, 422 files read as in the archives, init.cfg run, no unexpected error |
| `... run.py screen` | milestone c: first screen drawn, coarse statistics of the picture; no comparison with the original |
| `... run.py first_level`, `levels` | one level, all 63 levels: loads, draws, saves, ends with code 0 |
| `... run.py input` | milestone d: keyboard, mouse, a gamepad pretended by SDL choose QUIT in the dialog |
| `... run.py sound` | milestone d: loudness of the mixed sound in a level, silence when switched off |
| `... run.py format` | formats of printf with `long` |
| `python -I port/tools/survey.py --target android` (or `mingw`) | every unit compiles, no unlisted loss of pointer bits |
| `python -I port/tools/layouts.py`, `interfaces.py` | classes and functions that are declared more than once agree |
| `python -I port/tools/check_changes.py` | the entries of `overlay.json` keep the machine code of Visual C++ 6 |

`survey.py` and the tools after it read the copies in `build/run/overlay`: run `python -I port/tools/overlay.py build/run/overlay` first.

Environment variables for tests: `DUKEMP_HIDDEN=1`, `DUKEMP_SCRIPT=file` (keys, pointer, pictures and console commands at given times, `engine/check.cpp`), `DUKEMP_TEST_PAD=1`.
A crash prints addresses on stderr; `python -I port/tools/trace.py dukemp.exe < stderr.txt` names them.

## When src/ changes

- `overlay.py` stops with "0 times in FILE": the line of an entry has changed; correct the entry, or drop it when `src/` has the new line.
- New offsets as numbers: run `tools/offsets.py` again. A new unit: `config/link.json` brings it in.
- `src/granny`: see `port/granny/granny.cpp`; the stand-in goes when the real module is in `config/link.json`.
