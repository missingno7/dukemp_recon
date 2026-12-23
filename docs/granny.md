# granny.dll: plan for the reconstruction

Goal: matching C++ for the part of `granny.dll` (Granny 1.2b, RAD Game Tools, linked 2001-08-30) that the game needs: what the 52 exports used by `skmod` reach. It is a third-party library: own progress
line, never part of the game's number. GOG, CD and demo have the same file (SHA-256 39af024e...), so there is no second build to compare with.

## Toolchain (PROVEN unless marked)
| Part | Address | Compiler | Flags (profile) |
|---|---|---|---|
| Granny itself, 73 units | 0x1000-0x3c280 and the texture handler at 0x3c280 | VC6 SP5 without Processor Pack, C2 12.00.8966 = `C:/tools/msvc6_sp5` | `-O2 -Ob1 -Ow -G6 -GX -GR -ML` (`granny`) |
| Bink decoder in C | 0x3c6f0-0x4ab90 | VC6 SP4, C2 8799 = `C:/tools/msvc6_sp4` (the build from the Rich header; SP5 not tried on this code) | `-O2 -G6` (`bink`) |
| Bink blitters | 0x4ab90-0x4ff30, probably 0x47cb0 | MASM 6.14.8444, 9 objects; not in C:/tools (only 6.15.8803) | not reached except 0x4ff30 (upper bound: all) |
| C library | from 0x50000 | LIBC.LIB, single-threaded, 313 functions | not reconstructed |

- Changing one flag on 78 matched functions: `-Ob2` 67, `-Ob0` 54, without `-Ow` 71, `-G5` 47, `-Oy-` 23, `-Op` 73, without `-GX` 64. No effect: `-Ox -Gy`, `-Oa`, `-MD`, `-Gf`.
- `-Ow` is the surprising one: destructors of `list` users match only with it. `-GR`: the word in front of each vtable. The unit at 0x3c280 has none: it was compiled without `-GR` (add the flag `-GR-`).
- No code of the Visual C++ STL (NEGATIVE). The library has its own `list` and splay tree. No function inlining except inline members and templates.
- Inline assembler of the original: `lock inc/dec [eax]` in every export (STRONG), 64-bit multiply and divide in Bink (0x468d0, STRONG), `fistp` in 0x2fd80 (STRONG). Everything else in Granny proper is C++.
- The matching tools `ties.py`, `regs.py`, `slots.py`, `inl.py`, `c2dbg.py` know addresses inside the C2 of the Processor Pack. They do not work for this module. `attempt.py` and `search.py` do.

## Names and borders
- Original class names from RTTI (24, namespace `cas`; `system_clock`, `win32_system_clock` outside it): list in `src/granny/handlers.h` and NOTES of lane GRANNY. Everything else about classes is ours.
- Original names of the 101 exports with argument sizes; type names of arguments from the call log (`granny`, `granny_sequence`, `granny_real64`, ...); error names and texts in the table at 0x5f1c8.
- No source paths, no assertion texts (NEGATIVE). File names are ours. Units seem to be linked in reverse alphabetical order inside groups (HYPOTHESIS): use it only to choose a file name.
- Borders are PROVEN by the initialisers: every file starts with 6 pairs from one header (`granny_types.h`), files with vectors have 9 more (`geometry_constants.h`). Include the right header and the 12 or 30 small
  functions of the file match by themselves. The start of each unit is the first of these initialisers; list in the package table below.
- Style of names: classes and members `lower_case` for types and `CamelCase` for functions, members and variables, as the exports, `cas::` classes and log strings do. Placeholders for unknown fields: `field_1c`.
- Slots of a class are in `handlers.h`, `animation_affector.h`. Add a class to a header as soon as its vtable is used, with the vtable address.

## Scope (functions without filler, `tools/granny_scope.py`)
| | Functions | Bytes |
|---|---:|---:|
| Lower bound: calls, code addresses, vtables of classes that reached code constructs, start-up initialisers | 2,503 | 228,694 |
| of it initialisers and exit stubs | 1,280 | 10,103 |
| of it exception handler thunks (come with their function) | 255 | 2,550 |
| of it Bink | 116 | 54,627 |
| Upper bound: also the blitters reached only through tables that are filled at run time | 2,552 | 253,878 |

- `ik_affector` is never constructed by reached code. The 49 exports the game does not import are outside the scope; write them only if a package is finished early.
- Bink is really needed (PROVEN): `models/e02/world/club_table.grn` holds a texture that starts with `BIKi`, which 0x3c7f0 accepts. It is the only one of 760 models. The lead can leave B1-B4 for last.
- One source text for many functions: 197 functions with identical code up to addresses hold 28,239 bytes, of which 18,560 are repetitions (8 %). With the same shape of code 341 functions, 25,706 bytes of repetition
  (11 %). Initialisers are another 10,103 bytes (4 %). Template members as own functions at 0x3b000-0x3c280: 34 functions, 3,828 bytes. Containers are therefore a small share; the exports repeat most (pattern below).

## Packages (bytes of the lower bound; order = order of work, types become known early)
| Package | Units (start addresses) | Functions | Bytes |
|---|---|---:|---:|
| G1 types, containers, log, clock, streams | 0x10f0 0xebc0 0xf010 0x17f60 0x182d0 0x21da0 0x21ed0 0x2eab0-0x2ff70 0x30f90 0x31400, templates from 0x3ae00 | 371 | 16,246 |
| G2 vectors, matrices, normals | 0xfc80 0xff00 0x10830 0x15240 0x16de0 0x1e770 0x29d60 | 255 | 18,651 |
| G3 handlers, converters, affectors, proxies | 0x11070 0x1b2f0 0x1b3e0 0x1cc80 0x1d020 0x1d360 0x1db70 0x1dd10 0x1f010-0x1fce0 0x29080-0x29a90 0x2b150 0x2dd00 0x2e660 0x3c280 | 406 | 10,513 |
| G4 motions, curves, file sections | 0x1b4d0 0x20080-0x21830 0x22180 0x264d0-0x282d0 0x2dee0 | 472 | 23,217 |
| G5 mesh and skeleton | 0x111d0 | 78 | 15,754 |
| G6 | 0x18640 0x24ff0 0x25a10 | 145 | 13,238 |
| G7 loader, `rst_controller`, `rst_affector` | 0x226b0 0x2b430 0x2d820 | 188 | 18,599 |
| G8 session class, first half | 0x31c60-0x36000 | 72 | 10,851 |
| G9 session class, second half and helpers | 0x36000-0x3ae00 | 29 | 12,884 |
| G10, G11 exports | 0x14c0-0x74c0, 0x74c0-0xebc0 | 68 + 30 | 13,391 + 14,456 |
| G12 S3TC decoder | 0x30060 | 18 | 3,717 |
| B1-B4 Bink | 0x3c370-0x3f280, -0x42280, -0x45280, -0x4ab90 | 39 + 16 + 23 + 37 | 12,013 + 13,067 + 11,514 + 17,972 |

G1 to G3 first and by one or two people, as all others include their headers. Then G4-G7 in parallel. G8 and G9 share one class: one owner for `session.h`. G10/G11 only when the methods of `session` have
their signatures (the exports pass their arguments straight on). G12 and B1-B4 depend on nothing. 0x43830 (4,972 bytes) and 0x11a30 (3,278) are the largest functions. The purposes in the table come from
strings, RTTI and callers (HYPOTHESIS where no class name is given).

## Patterns that match (from the pilot)
- Constructors use initializer lists, also in `list_node`; members assigned in the body give other code. Destructors of list owners: the plainest loop.
- Results of an expression that is used twice go into a named variable (`Shift`, `T`, `Result`). In the exports, failing checks `return` early; nested `else` gives another order of blocks.
- `for (Index = 1; Index < 3; ++Index) Sum += A[Row][Index] * B[Index][Column]` with the first product in front of the loop: all vector code is such small loops. `while (Size--) *To++ = *From++` becomes `rep movs`.
- Exports: `entrance` object (lock inc, wait loop, lock dec), `call_log_entry Call(Log, "Name")`, `if (Call.IsDetailed())` with one `Argument` per parameter, `try { look up the handle; check pointers; call the session }
  catch (...) { return Call.End(GrannyUnknownError); }`. The counter must be `volatile`. `src/granny/granny.cpp` has four; most others are the same frame with other arguments.
- Lookup in a splay tree by value: `bool Get(K Key, V &Result)`; a version that returns the node or a pointer gives other code.
- Static data of a unit: write the original initialiser; the checker compares it.
- Pointers to file data are parameters of the block's own type, not `void const *` with a cast. Loop bounds and row steps get a name before the loops. The last index taken from a shifted word has no mask (0x30060).
- Name the object before calling a method on a returned pointer; without that the argument is pushed first.
- The initialisers of a unit are placed only after its first function is strict. A function in the initialiser block whose body is one `ret` (0x30150) is a file-static object with an empty constructor.
- Open question: 0x1e770 copies 3x3 arguments row by row; every spelling tried became `rep movs`.

## Avoid
- Names from later Granny versions (2.x) or from memory of the SDK. Only what this file or `skmod` proves counts as original.
- `-Ob2` habits of the game's code: a helper that is called in the original is not `inline` here.
- Trusting the library name `basic_string::~basic_string` at 0x14a0: it is one `ret`, shared by all empty destructors (false hit of `libident.py`).
- Binding a folded function to one class only: 0x1f100, 0x1f130, 0x1f170, 0x29650 serve three list types.

## Checker
The rules that only this module needs are in `tools/match.py` (RTTI word in front of a vtable, `place_by_unit`), `tools/cc.py` (compiler by profile) and `tools/asmlist.py` (lock prefix); `tools/attacks.py granny` tests them. In the main tree since 2026-12-23, approved by the owner of the project.
