# Survey: src/ in front of a 64-bit compiler

Clang 19 of the Android NDK 28.2, `aarch64-linux-android29` (21 since 2026-12-26), syntax only, C++98 with Microsoft extensions. 510 C++ units of `config/link.json`.
Repeat it with `python -I port/tools/survey.py --raw`; after the port layer without `--raw`.

## Unmodified, without the port layer: 1 of 510 units compiles

| Places | Class | Answer of the port |
|---:|---|---|
| 541 | names of Microsoft's C library that are missing (`_stricmp`, `_alloca`, `min`, `max` ...) | `include/crt_posix.h`, `prelude.h` |
| 95 | pointer cast to a smaller integer | changed in `overlay.json` where a pointer is lost; where the value is only a number it is listed with its reason in `pointer_casts.txt` |
| 40 | no matching function (`va_list`, `size_t`) | `overlay.json` |
| 38 | missing system header (`windows.h`, `direct.h`, `io.h` ...) | tiny headers; device drivers replaced |
| 37 | incomplete types (`struct _stat`) | `prelude.h` |
| 20 | inline assembler of x86 | `functions/`, `engine/cpuid.cpp` |
| 19 | variable of `for` used behind the loop | `overlay.json` |
| 15 | names of Windows | tiny `windows.h` |
| 16 | unknown type, no conversion | headers |
| 9 | others: `operator new`, pointer < 0, void pointer to function | `overlay.json` |

The compiler stops counting in a unit after a missing header, so more shows only behind the first layer.

## With the port layer: 592 of 592 units, all four targets (`android`, `armv7`, `mingw`, `mingw32`)

These are all units of the modules in the port, Granny and Bink included. 13 units are not compiled (`replaced.txt`).

## What the compiler does not say

These broke at run time; each has a tool that finds the class again.

| Fault | Tool |
|---|---|
| the same class declared twice with different places of its members, or once with `int` where the other has a pointer | `tools/layouts.py`: 1189 classes, 56 pairs of views, `src/` against `port/` too; `include/snd_layout.h` stops the build for `snd_element_t` |
| offsets as numbers in tables | `tools/offsets.py` |
| functions declared differently on the two sides of a module border (`float`/`double`, `int`/pointer) | `tools/interfaces.py`: 667 functions, and the virtual functions of classes that are declared more than once |
| distances between memory blocks in `int` (fails only with some addresses) | clang `-Wshorten-64-to-32`, read by hand |
| sizes with 4-byte pointers as numbers | `tools/sizes.py`: every line that measures memory with a number is judged in `sizes.txt`. It sees sums, large file blocks and structures in files, no guarantee for other forms |
| `long` in formats and files (64 bits on Android) | `include/long_format.h`, `tests/long_format.cpp` |

## Layouts that the reconstruction had lost (2026-12-26)

The same machine code can come from `0x38` and from `sizeof`. Read for this: casts between classes (89 pairs, their members compared with 32 and with 64 bits), casts of memory to numbers and back, steps and strides in bytes,
buffers of `char`, `memset` and `memcpy` over several members, relocation of blocks, and every structure that is read from a file or written to one. Five faults; the data of the game reaches only the first:

| Place | With 64 bits | Now |
|---|---|---|
| `decal_wrap_e` and `decal_pmd_e`, saved states and demos | the original writes the structures as they lie in memory, pointers of 4 bytes included. The port read the right number of bytes into members that lie elsewhere, so the marks in the four demos of the disc were lost; its own states were not those of the original | `include/decal_file.h`: the format of the original for reading and writing; states of the versions 0.1 to 0.12 are recognized and read |
| `snd_element_t` in `platform/sound.cpp` | `tag` was an `int` there and a `ptrdiff_t` in the engine: the members behind it lay 8 bytes apart, and the pointer to the voice lay on `priofactor`. Only a call of `snd_priofactor`, which the game never makes, would have damaged it | one type; `include/snd_layout.h` |
| `decal_wrap_e::compute_shard_size` | the head of a shard has 56 bytes, 36 were counted: written past the end with 9 points or fewer; the game uses 72 and 384 | `sizeof` in `src/` |
| `psm_alloc_inst` | the head has 80 bytes, 48 were counted: each instance written 32 bytes past the end; no model of the game is a `.psm` that is drawn | `sizeof` in `src/` |
| leaves of the collision trees, `cd_object.cpp` | a leaf has 68 bytes in front of its triangles, 56 were counted: the last three triangles lay in the next node; nothing in the game makes such a mesh | `sizeof` in `src/` |

Numbers that are right and stay: heads of file formats (`.pmd`, `.psm`, `.gdt`, `.bsp`, pictures, archives), whose structures hold no pointer in the part that is read; `PMD_FILE_*` end where the first pointer begins.
A size can stand for memory and for a file at once: with `sizeof` alone the block of a decal was right in memory, and the demos were read out of step (`tests/run.py demos`).

## Assembler

7 files in `src/p3shared/simd`: not used, the engine has a C++ version of each. Inline assembler in `rgb.cpp`, `vmath.cpp`, `vstring.cpp`, `cpuid.cpp`, `sys.cpp`: replaced.
`dx8.cpp` is not part of the port.
