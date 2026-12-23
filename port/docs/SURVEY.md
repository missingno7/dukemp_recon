# Survey: src/ in front of a 64-bit compiler

Clang 19 of the Android NDK 28.2, `aarch64-linux-android29`, syntax only, C++98 with Microsoft extensions. 510 C++ units of `config/link.json`.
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

## With the port layer: 497 of 497 units, both targets

13 units are not compiled (`replaced.txt`).

## What the compiler does not say

These broke at run time; each has a tool that finds the class again.

| Fault | Tool |
|---|---|
| the same class declared twice with different places of its members, or once with `int` where the other has a pointer | `tools/layouts.py`: 831 classes, 48 pairs of views |
| offsets as numbers in tables | `tools/offsets.py` |
| functions declared differently on the two sides of a module border (`float`/`double`, `int`/pointer) | `tools/interfaces.py`: 665 functions |
| distances between memory blocks in `int` (fails only with some addresses) | clang `-Wshorten-64-to-32`, read by hand |
| sizes with 4-byte pointers as numbers | search for literals, read by hand: no guarantee that none is left |
| `long` in formats and files (64 bits on Android) | `include/long_format.h`, `tests/long_format.cpp` |

## Assembler

7 files in `src/p3shared/simd`: not used, the engine has a C++ version of each. Inline assembler in `rgb.cpp`, `vmath.cpp`, `vstring.cpp`, `cpuid.cpp`, `sys.cpp`: replaced.
`dx8.cpp` is not part of the port.
