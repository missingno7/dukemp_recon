# Building and testing the port

Nothing is downloaded by the build. What it needs is found by these variables; the defaults are the places on the computer where the port was begun.

| What | Version | CMake variable |
|---|---|---|
| Android NDK (its Clang compiles both targets) | 28.2.13676358 | environment `ANDROID_NDK` |
| MSYS2 mingw64: GCC links, binutils | | `DUKEMP_BINUTILS`, `port/toolchain-pc.cmake` |
| SDL3 for MinGW | 3.4.16, `C:/tools/sdl3-3.4.16-mingw` | `port/toolchain-pc.cmake` |
| SDL3 for Android: the official `SDL3-devel-3.4.16-android.zip` | `C:/tools/sdl3-3.4.16-android/dl` | environment `DUKEMP_SDL_ZIP`; Gradle checks its SHA-256 and unpacks it |
| Android SDK 36, CMake 3.30.4 of the SDK, JDK 17, Gradle 8.14.3, Android Gradle plugin 8.13.0 | | `ANDROID_HOME`, `JAVA_HOME` |
| Sources of libogg 1.1.3 and libvorbis 1.2.0 (BSD licence of Xiph.Org) | found in `D:/Prog/icytower_rerecon/third_party`, only read | `DUKEMP_XIPH` (for Gradle in the environment) |
| Python 3, CMake 3.22, Ninja | | |

libvorbis 1.2.0 is old and has known faults with damaged files. The port reads only the files of the game; a newer version in the same folder layout would be better.
None of these third-party files belongs into this repository.

## PC (64-bit Windows)

    cmake -S port -B build/run/pc -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/toolchain-pc.cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo
    ninja -C build/run/pc -j6

The build puts `SDL3.dll` beside `dukemp.exe`. To play: put the folder with both into the folder of the game and start `dukemp.exe`. It finds the game in its own folder or the one above and writes only
into its own folder (into `dukemp-port` when it lies among the files of the game). For work on the port: `DUKEMP_DATA` = the folder of the game (only read), current folder = the place for what the game writes.

A 32-bit program, only to test the 32-bit code: the same with `port/toolchain-pc32.cmake`; it needs mingw32 of MSYS2 and SDL3 for it.

## Linux (64-bit x86 and ARM64)

    cmake -S port -B out -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/toolchain-linux.cmake -DDUKEMP_SDL=<installed SDL3> -DDUKEMP_XIPH=<folder> -DCMAKE_BUILD_TYPE=RelWithDebInfo
    ninja -C out main

Needs Clang (21 was used), binutils and Python 3. `-DDUKEMP_SYSROOT=` takes headers and libraries of an older system: with those of Ubuntu 22.04 the program needs glibc 2.34 or newer. The build copies `libSDL3.so.0` beside
`dukemp`, where it is looked for first. `-DDUKEMP_CPU=aarch64` builds for ARM64 on a PC and needs a sysroot. `port/linux/pack.sh` makes the folder of an AppImage or of PortMaster. To play: as on Windows. The checks below run there too: `--exe out/dukemp --data <folder of the game>`.

## Other systems

[PLATFORMS.md](PLATFORMS.md): macOS, Raspberry Pi, handhelds, Switch. `.github/workflows/port.yml` builds them on GitHub. `python -I port/tests/empty.py PROGRAM` starts a program without any file of the game and tells whether the engine comes up; it works everywhere.

## A release

Build Windows and both APKs from a clean copy of the committed source, take the other programs from a run of `.github/workflows/port.yml` at the same commit (`gh run download RUN -D BUILT`; Linux x86-64 too, it needs only glibc 2.31), then `port/tools/release.py ... --built BUILT`. It packs the programs with their instructions and licences and stops when one of them names a folder of this computer.
It signs the APK with the key of the releases (`port/tools/sign_apk.py`), which lies outside the repository, in `dukemp-signing` of the user's home folder. An APK signed with it goes over the first one of version 0.1, which had
the debug key; afterwards no build with the debug key goes over it any more, so APKs for that device need `sign_apk.py` too.

The icon is drawn by `port/tools/icon.py` and is our own; `--check` shows whether the files of `port/icon/` and `port/android/src/main/res/` still are what it draws.

## Android (Android 10 and newer, arm64-v8a and x86_64)

    gradle --offline -p port/android assembleDebug            # -Pabi=x86_64: only the one of an emulator on a PC

gives `build/run/android/gradle/outputs/apk/debug/dukemp-debug.apk`. All that is made goes to `build/run/android`. The APK has no data of the game and is signed with the debug key of the computer.
Android Studio would write `port/android/local.properties` and `port/android/.gradle/`: these two belong into `.gitignore`.

For Android 5 and newer on 32-bit ARM: `-Plegacy=true` ([PLATFORMS.md](PLATFORMS.md)).

To play: copy the folder of the game (with `prism3d.ini` and `duke` in it) to the device, start the app and choose that folder. The app copies it (227 MB) into its own storage; the original can then be deleted.

For a phone that is used for playing: `gradle --offline -p port/android assembleRelease` gives `outputs/apk/release/dukemp-release.apk`. The native program is the same file as in the debug APK (`-O2`, stripped; the symbols for `trace.py`
stay in `build/run/android/cmake`). It is not debuggable, ignores the variables for tests, and is signed with the debug key too, so it goes over an installed debug build without losing the data of the game. `-Ptests=true`: a release build that `android.py --apk ...` can drive.

An emulator of its own for the tests, without a window; the folder keeps it apart from other ones:

    set ANDROID_AVD_HOME=<repository>/build/run/avd
    avdmanager create avd -n DukeMP -k "system-images;android-36;google_apis;x86_64" -d pixel_6
    emulator -avd DukeMP -port 5580 -no-window -no-audio -no-boot-anim -no-snapshot -gpu host
    python -I port/tests/android.py                             # installs the APK, brings the data with adb, runs the checks below

## Checks

| Command | What it shows |
|---|---|
| `python -I port/tests/run.py` | all below but `levels`; the window stays hidden, nothing is heard |
| `... run.py start` | milestone b: archives mounted, 422 files read as in the archives, init.cfg run, no unexpected error |
| `... run.py screen` | logos and main menu drawn, coarse statistics of the picture; no comparison with the original |
| `... run.py touch` | each control for fingers gives its impulse and nothing else; 22 situations show their own controls; held ones stay, none flickers; none with a gamepad; a finger works the menu; a lost GL context |
| `... run.py first_level`, `levels` | one level, all 63 levels: loads, draws, saves, ends with code 0; `--window 1600x720`: in that size |
| `... run.py demos` | the four demos of the disc begin: whole saved states of the original are read in step |
| `... run.py frames` | a walk and a jump are the same at 30, 60, 120 and 240 frames in a second, and the steps are even |
| `... run.py shapes` | a wide window frames the world as the original: the width of 4:3, less above and below; shots fly equally far; size and render scale change while the game runs; with `r_widescreen 100` all of the 4:3 picture and more at the sides |
| `... run.py filters` | a level with each of the four texture filters: each looks different, anisotropic shows more of the road |
| `... run.py drivers` | the menu and a level look the same with OpenGL 3.3, ES 3.0 and ES 2.0, and through ANGLE where the Android emulator is installed |
| `... run.py limit` | the limits for frames in a second, with and without waiting for the screen, by the clock of the computer |
| `... run.py input` | milestone d: keyboard, mouse, a gamepad pretended by SDL choose QUIT in the menu |
| `... run.py sound` | milestone d: loudness of the mixed sound in a level, silence when switched off |
| `... run.py granny` | all 760 models and 572 animations of the game against a reader of its own for the files: bones, poses, vertices, normals, rays, attachments; every block of memory above 4 GB and at the edge of a forbidden page. First `ninja -C build/run/pc granny_dump` |
| `... run.py format` | formats of printf with `long` |
| `python -I port/tests/play.py campaign` | the whole game from NEW GAME to the credits and back to the menu, every level left through its own way out; `--difficulty 0`, `1`, `2`; about ten minutes |
| `... play.py nukes` | the same with all nukes of the hardest game: the hidden boss, the marks on the card, the X3000 |
| `... play.py things` | every switch, ladder, teleporter, item, breakable thing of all levels; about twenty minutes. Its notes are for a person to read |
| `... play.py enemies`, `weapons`, `cars`, `death` | every class of enemy; every weapon, kick, jetpack, look, zoom; the traffic of episode 2; death and the way back to the checkpoint |
| `... play.py bars` | hangs on the monkey bars of three levels and holds left and right: he has to move on evenly; half a minute |
| `... play.py keep`, `saves`, `menus` | F5 and F9 in every level; files, cards and pages of the saved games, also after a new start; every page and entry of the menus |
| `python -I port/tests/android.py` | the nine below, on a device or emulator; about five minutes |
| `... android.py setup` | first start: the picker of the system, a missing file is named, the copy has no difference |
| `... android.py screen`, `level` | menu and level against the pictures of the PC program; state saved; clean end |
| `... android.py touch` | real touches: Duke walks, the menu button opens the menu |
| `... android.py results` | the results of a part: a tap leads to the next part |
| `... android.py options` | the graphics options with a finger: what is chosen is kept |
| `... android.py pause`, `lost`, `back` | Home and return, lost GL context, Back is Escape |
| `python -I port/tests/android_moments.py` | the app is left while it loads, shows a film, saves, fights; turned, resized, ended by the system; no sound, no room, nothing writable; about ten minutes |
| `python -I port/tests/sanitize.py [menu fight saves pool levels]` | AddressSanitizer and UndefinedBehaviorSanitizer find nothing but the places listed in it; see below |
| `python3 port/tests/sanitize/linux.py ~/lin_memory/dukemp GAME [levels]` | in Linux: MemorySanitizer, nothing is used that was never written |
| `python -I port/tests/soak.py EXE GAME --hours 5 --seeds 1 2 3` | hours of play with random but reproducible keys; memory, open files, errors |
| `python -I port/tools/survey.py --target android` (or `mingw`) | every unit compiles, no unlisted loss of pointer bits |
| `python -I port/tools/layouts.py`, `interfaces.py` | classes, functions and virtual functions that are declared more than once agree, in `src/` and in `port/` |
| `python -I port/tools/sizes.py` | no unjudged size as a number (`port/sizes.txt`) |
| `python -I port/tools/check_changes.py` | the entries of `overlay.json` keep the machine code of Visual C++ 6 |

`survey.py` and the tools after it read the copies in `build/run/overlay`: run `python -I port/tools/overlay.py build/run/overlay` first.

The builds for the sanitizers are only for tests:

    cmake -S port -B build/run/san -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/tests/sanitize/toolchain.cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo          # needs an LLVM for Windows, DUKEMP_LLVM
    cmake -S port -B ~/lin_memory -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/tests/sanitize/toolchain-linux.cmake -DDUKEMP_SAN=memory -DCMAKE_BUILD_TYPE=RelWithDebInfo     # in Linux or WSL; also thread, address, none

The one for Linux draws nothing and does not wait for the screen: with `none` it plays an hour in some minutes, for `soak.py`.

`port/tests/sanitize/toolchain-align.cmake` builds a 32-bit program that reports every access to an address that is not aligned (for ARMv7).

Environment variables for tests: `DUKEMP_GL=core`, `es3` or `es2` (only that OpenGL; for players too), `DUKEMP_RAM_MB=48` (as if the computer had that much memory), `DUKEMP_HIDDEN=1`, `DUKEMP_WINDOW=1600x720` (a window of that size in the place of the whole screen), `DUKEMP_STEP=8333` (every frame lasts that many microseconds), `DUKEMP_CLOCK=4294940` (the clock starts as if the program had run that many seconds: 2147460 and 4294940 are shortly before the ends of 31 and 32 bits of milliseconds), `DUKEMP_SCRIPT=file` (keys, pointer, pictures and console commands at given times, `engine/check.cpp`), `DUKEMP_TEST_PAD=1`, `DUKEMP_TALK=1` (lines of the script come on standard input and are answered on standard output, `engine/check.cpp`; together with `DUKEMP_STEP` nothing is shown and the game runs as fast as it can),
`DUKEMP_TOUCH=1` (controls for fingers on the PC). The debug APK takes them from the intent: `am start -n org.dukemp.port/.GameActivity --es DUKEMP_SCRIPT script.txt`.
A crash prints addresses on stderr; `python -I port/tools/trace.py dukemp.exe < stderr.txt` names them.

## When src/ changes

- `overlay.py` stops with "0 times in FILE": the line of an entry has changed; correct the entry, or drop it when `src/` has the new line.
- New offsets as numbers: run `tools/offsets.py` again. A new unit: `config/link.json` brings it in.
- `overlay.py` says "drop its draft": `src/granny` has a function of `port/drafts.json` now; delete that line of the list.
