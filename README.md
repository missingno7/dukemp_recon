# Duke Nukem: Manhattan Project, reconstructed source

The source code of Duke Nukem: Manhattan Project (Sunstorm Interactive, 2002) and its Prism3D engine (SCS Software), in a form that
compiles back into the original machine code.

As far as we know, neither the game nor this version of the engine was ever released as source. This project reconstructs them function by
function. A function counts as done only when the original compiler produces the same bytes as the original program, and every address in it
points to the right place.

**The game builds and runs from this source.** `python -I tools/build.py` makes all programs of the game except `granny.dll`, the animation library
of a third party ([docs/build.md](docs/build.md)). The port in `port/` uses our reconstruction of that library too, for the part the game needs. A few functions are not exact yet; the build uses the closest version of each. You need the
data of the original game. A short test beside the original found no difference in behaviour ([docs/runtime.md](docs/runtime.md)).

## Status

<!-- progress:begin -->

| Part | Byte-identical (STRICT) | Functions | Bytes |
|---|---|---:|---:|
| Game code (duke_base.dll) | `█████████████████████████████░` 99.8% | 8,695 / 8,697 | 1,139,907 / 1,141,844 |
| Shared engine library (p3shared.dll) | `█████████████████████████████░` 98.6% | 1,603 / 1,605 | 191,675 / 194,346 |
| Engine and main program (prism3d.exe) | `██████████████████████████████` 100.0% | 1,279 / 1,279 | 145,774 / 145,774 |
| OpenGL renderer (gl.dll) | `██████████████████████████████` 100.0% | 67 / 67 | 23,785 / 23,785 |
| Direct3D 8 renderer (dx8.dll) | `██████████████████████████████` 100.0% | 135 / 135 | 22,888 / 22,888 |
| Model code (pmd.dll, psm.dll, skmod.dll) | `██████████████████████████████` 100.0% | 314 / 314 | 64,006 / 64,006 |
| Image, sound and other loaders (loaders.dll) | `██████████████████████████████` 100.0% | 74 / 74 | 24,131 / 24,131 |
| Sound, input and client (ds8.dll, input.dll, client.dll) | `██████████████████████████████` 100.0% | 166 / 166 | 27,412 / 27,412 |
| **Total** | `█████████████████████████████░` 99.7% | 12,333 / 12,337 | 1,639,578 / 1,644,186 |

Of this, 105 functions (38,807 bytes) come from source that our tools generate: the functions that connect the modules. The game classes were first drafted by a tool and are now written and maintained by hand. 1,127 matched functions still have a placeholder name such as `sub_e1930` or `vf_94`, and many members one such as `field_fa8`, because the original names are unknown. "Functions" includes the small pieces the compiler adds, such as start-up code and exception handlers. 2,393 of the matched ones are clean-up code for exceptions; the checker compares it together with the function it belongs to.

3,366 of the matched functions use at least one variable or helper whose original name is unknown. There the bytes prove the code, and the checker proves that our source always means the same thing by our name for it.

67 of the matched functions (40,735 bytes) contain a small helper in inline assembler, because the original had it there. Every such helper is on an approved list with evidence that the checker tests ([config/assembly.json](config/assembly.json)). A further 91 functions (12,777 bytes) come from separate assembler files, which the original had for the fast versions of the vector and matrix routines ([src/p3shared/simd](src/p3shared/simd)). The checker proves this from the original machine code. All other assembler is rejected.

Not part of the game and not counted above: `granny.dll`, a library of a third party. We reconstruct only what the game uses.

| Library | Byte-identical (STRICT) | Functions | Bytes |
|---|---|---:|---:|
| granny.dll, part the game uses | `█████████████████████████████░` 98.0% | 2,496 / 2,502 | 224,257 / 228,700 |

<!-- progress:end -->

The target is the **GOG version (1.0.1)**. Two functions in its `duke_base.dll` were edited by GOG after the game was built. They are
compared with the unedited official 1.0.1 patch and reported separately.

**What counts.** Only exact matches. "Nearly the same" is not counted, and neither is a function where some address is still unproven.
Third-party code is left out of the totals: the Microsoft C runtime, Granny, Ogg and Vorbis, and the launcher `dukenukemmp.exe`.

**Sound libraries: done.** `ogg.dll`, `vorbis.dll` and `vorbisfile.dll` did not need to be reconstructed. Compiled from the public Xiph.Org source of
December 2001, all three files are identical to the originals except for the build time stamps ([details](docs/sources.md)).

**What it does not show.** The numbers compare function by function. The linked programs are compared too, and `loaders.dll` and `input.dll` are identical files except for the build time stamps; the others are not yet
([docs/linking.md](docs/linking.md)).

## How it works

**The original program is the judge.** The game was built with Visual C++ 6.0 (Service Pack 5 with the Processor Pack). We use the same
compiler. It is sensitive to how code is written, so an exact match also rules out many wrong guesses about the source.

**Other sources fill in what the bytes cannot say:**

| Source | What it gives us |
|---|---|
| `pmd.dll` from the game itself | Left-over debug information: original names, types and class layouts for the core of the engine |
| Names exported by `p3shared.dll` and `prism3d.exe` | Original C++ function names, for `p3shared.dll` mostly with their parameter types |
| Property tables in `duke_base.dll` | Class and property names of the game objects, with their position in memory |
| `p3builder.exe` from the level editor on the CD | A build of part of the engine without optimization, which shows the original order of statements and small helper functions |
| The CD version, the 1.0.1 patch and the demo | Other builds of the same code |
| Public source of zlib and the Independent JPEG Group | Parts of the decompression and JPEG code in `p3shared.dll` |

These are only clues. The target program decides whether they fit.

A few rules keep the result honest:

- No tricks: no original machine code pasted into the source. Assembly appears only where the original programmers wrote assembly, with evidence for each case.
- A name we had to invent is never presented as original.
- The checker is tested with deliberate mistakes that it has to reject.
- Results that were accepted once are checked again on every run.

## Port

[`port/`](port) turns the same source into a 64-bit program for Windows, Linux and Android. Window, picture, sound and input are written on SDL3 instead of DirectX. It is a separate layer: it never changes
`src/`, which stays the reconstruction ([design](port/docs/ARCHITECTURE.md), [building](port/docs/BUILD.md), [other platforms](port/docs/PLATFORMS.md)). On a 64-bit PC a script plays the whole game, from the first level to the closing credits, on all three difficulties ([`play.py`](port/tests/play.py)); it puts the player at each place, so no person has walked all the ways yet. The Android app is played by touch and runs on a phone at 120 frames per second; long play on a phone is not tested yet. Characters move with the reconstructed Granny.

## What you need

This repository holds source code, tools and documentation. It does not contain game data, original programs or compilers.

| To do this | You need |
|---|---|
| Read or study the source | Nothing else |
| Compile it and compare it with the original | Windows, Python 3.11 or later with `capstone` and `pefile`, Visual C++ 6.0 SP5 with the Processor Pack in `C:\tools\msvc6_sp5_pp` ([details](docs/toolchain.md)), your own GOG copy of the game in `assets/gog`, and the official 1.0.1 patch files in `research/ref/patch` |

```powershell
python -I tools/pelib.py              # check that the game files are the expected version
python -I tools/verify.py --report    # compile everything and compare it with the original
python -I tools/readme.py             # update the progress table above
```

## Source tree

| Directory | Contents |
|---|---|
| [`src/duke_base`](src/duke_base) | Game code |
| [`src/p3shared`](src/p3shared) | Shared engine library |
| [`src/prism3d`](src/prism3d) | Engine and main program |
| [`src/pmd`](src/pmd) | Character model driver (pmd.dll) |
| [`src/gl`](src/gl), [`src/dx8`](src/dx8) | OpenGL and Direct3D 8 renderers |
| [`src/psm`](src/psm), [`src/skmod`](src/skmod) | Static and skeletal model drivers |
| [`src/loaders`](src/loaders) | Image, font and shader loaders |
| [`src/ds8`](src/ds8), [`src/input`](src/input), [`src/client`](src/client) | Sound, input and client |
| [`src/vexgen`](src/vexgen) | Functions that connect the modules, shared by several programs |
| [`src/include`](src/include) | Headers |
| [`port`](port) | The 64-bit port on SDL3 |
| [`tools`](tools) | Comparison, analysis and generators |
| [`config`](config) | Compiler and game file hashes, list of source files, accepted functions |
| [`db`](db) | Generated lists of functions and names |
| [`docs`](docs) | [Findings](docs/findings.md), [plan](docs/campaign.md), [Toolchain](docs/toolchain.md), [matching rules](docs/matching.md), [linking](docs/linking.md), [source patterns](docs/idioms.md), [external sources](docs/external.md), [public source used](docs/sources.md) |

[AGENTS.md](AGENTS.md) has the working rules for contributors.

## Legal

This is an unofficial project for study and preservation. It is not affiliated with the owners of Duke Nukem, Sunstorm Interactive or SCS
Software. You need your own legally obtained copy of the game.
