# Linking whole modules

Matching functions one by one does not show unused data, the order of functions or the number of source files. Linking a whole module does.
`python -I tools/linkdll.py [-v] client` compiles and links `client.dll` with the original linker and compares the complete file.
`--force` also links modules with missing functions. That is a diagnosis, never a match. No order file is used, nothing is patched.

## State

| module | C++ objects, ours / original | order of our functions | variables of the interface tables | open |
|---|---|---|---|---|
| client | 4 / 4 | same | same | removed functions of the first object, see below |
| input | 2 / 2 | same | same | `joy_process` (0x2290); libraries of the DirectX 8.1 SDK. `.data` is identical |
| pmd | 5 / 5 | same | not compared by name | 5 functions; Rich header and imports are the same; debug information |
| skmod | 2 / 2 | same | same | 9 functions, the mesh description table 0x8fa0 |
| gl | 3 / 3 | same | same | 7 functions without source, `hw_flush` |
| dx8 | 2 / 2 | 58 of 60 | same | 9 functions without source; `d3d8.lib` of 8.1 |
| loaders | 12 / 14 | same | same | 8 functions without source, the objects of the script preprocessor (0x4700) and of the shader parser (0x4d70) |
| psm | 2 / 5 | same | one name unknown (0xc5b0) | 10 functions and 3 operation tables the rest refers to, the code behind them (0x4d10-0x8360); borders of three objects |

client is **not** identical. 666 bytes differ, all in addresses and header fields; `.data` agrees. The first object of the original still leaves a trace of functions the linker removed: one import of
p3shared, one of the C runtime and floating point start-up. We have only its variable `r_screen_size` (`src/client/camera.cpp`). With invented functions of that kind the whole file can be made identical
(tried on 2026-12-22, STRONG evidence that everything else is right), but nothing shows what those functions were, so they are not in the source and client does not count as a complete match.
The fourth object is an empty file here; what it was is unknown.

## What the link shows

- Interface tables: `vexgen/*_if.cpp` are included at the end of the DLL source. PROVEN for pmd (line records), STRONG for the others (order of functions
  and variables, number of objects).
- `operator new/delete` are the first inline functions of the headers and the project uses automatic precompiled headers (`/YX`, default of VC6 projects). The
  compiler then emits an inline function only when the source has consumed as much inline code as stood before it in the headers. STRONG: gives the position
  of `operator delete` in client, skmod, dx8 and pmd. CL stops with an internal error if `/YX` is used in a directory with a name of more than about 50 characters.
- Which modules were built with `/YX`, tested on all accepted functions and on the order of functions (2026-12-23, `-YX` against none): duke_base 43 misplaced functions against 257, p3shared 20 against 45 and
  8 functions lost without it (STRONG: both modules as a whole). prism3d.exe loses `snd_restart` and `find_contacts` with it, whatever inline code stands in front (STRONG: built without, or with a .pch that covers
  nothing; the two look the same). client, pmd and skmod have fewer misplaced functions with it; input, gl, dx8, loaders, psm and ds8 do not decide.
- `.bss`: variables stand in the order of a hash of their name. Within one bucket the one declared first has the higher address. This gives the order in which the
  headers were included. Variables with `= 0` follow behind all others. STRONG (client, input, dx8, gl, skmod, psm, loaders).
- The slot of a variable therefore tests a name. Agreeing: `client`, `input_dlguard`, `dinput_device`, `dinput_hinst`, `dx8_device`, `psm_loader_handle`,
  `loader_handle[16]`. HYPOTHESIS: about one candidate in 200 fits by chance.
- `mm_alloc_mem_fix` is declared in `mem_if.cpp` and never looked up. Name PROVEN in pmd; it is the one unreferenced slot of every other module.
- Old names of the C library (`stricmp`, `strlwr`, `strnicmp`, not `_stricmp`): each costs one object 12:7291 of `OLDNAMES.LIB` in the Rich header. The count
  agrees in skmod 2, psm 1, pmd 1, loaders 2, p3shared 6 and in the modules with none. STRONG.
- Libraries: `kernel32.lib` before `p3shared.lib`, C runtime last. input: `dxguid.lib dinput8.lib kernel32.lib`. skmod: `granny.lib` before `p3shared.lib`.
  Import libraries without ordinals. dx8, input and ds8 used the libraries of DirectX 8.1 (compiler builds 9178, 9210), we have those of 8.0 (8830, 8755). PROVEN.
- `Rich` tool 1 counts imports including those of removed code: `_onexit` and `__dllonexit` come with every module.

C++ objects according to the Rich headers, all modules: duke_base 318, p3shared 115, prism3d 65 plus runtime library, loaders 14, pmd 5, psm 5, client 4, gl 3, dx8 2, ds8 2, input 2, skmod 2.

## Precompiled headers and the place of inline functions

How CL 12.00.8804 treats `/YX /Fp<file>` (PROVEN by small test units, lane PCH):

- An existing .pch is used only if all its header lines are the first header lines of the unit, `#define`, `#pragma` and `#if` lines between them included; `<x.h>` and `"x.h"` count as the same. The remaining headers are
  compiled normally and the file stays unchanged. In every other case the unit writes the file anew with all of its own headers. It is never extended.
- The header part ends at the first line of code or at `#pragma hdrstop`. A unit that starts with a declaration writes an empty .pch, which fits every later unit: from then on all compile as without `/YX`.
- So the result depends on the order of compilation, but only through this one question: which leading headers are covered.
- The body of an inline function from a covered header is compiled when the source has consumed about as much inline code as stands in front of that body in the headers, otherwise at the end of the file. A unit that creates
  the .pch does this a constant amount later than one that uses it. A body from a header that is not covered is compiled behind its first caller.

Did the original units share one .pch?

- NEGATIVE for duke_base: every unit was compiled with each number of its leading headers covered (315 units). Covering fewer headers never makes a function match and moves more functions away (1 header: 201 misplaced, half 73,
  all 42 at the time of that test); decal_wrap_e is the only unit that gets better, by one function. What we do, one fresh .pch per unit, is the best state. That fits units whose header lists differ early, so that each writes the file anew (HYPOTHESIS).
- NEGATIVE for p3shared 0x25550, 0x25600, 0x25770, the case that suggested it: they are exact in one ordinary compile if the lists stand in front of the vectors in the headers (PROVEN).
- No build mode with a foreign .pch is therefore needed.

What misplaced inline functions show instead:

- Too early: inline code is missing in our headers. Unused filler functions in front of all headers (a test, never source) put `get_evalue_root` of boss_queenroach_e and both functions of actor_proj_homing_grenade_e into place, three of
  four in monst_gatoroid, one of two in actor_debris_e and actor_camera_e (STRONG). The type records of pmd.dll name about 60 inline methods of the vector, matrix and rectangle classes that our `p3_math.h` only declares. Bodies
  written for those of `vec3_t` and `vec4_t` as an experiment brought three more units of duke_base into order and lost one function (HYPOTHESIS: these are the missing code).
- An upper bound: 0xe4bd0 fails if about 3000 more statements stand in front of `~vptrlist_t`.
- Wrong unit borders: the linker takes a function that several objects have from the first one. `operator-` of the vectors (0x5e10) stands among the functions of `cd_box_t` although `cd_object_t` in front of it calls it, so 0x3490-0x617f is one
  object (STRONG). `cd_multi_t::build_end` has no unwind states for its lists, so `~vdatalist_t` was compiled before it; that never happens if cd_multi is a unit of its own (STRONG: 0x3490-0x9099 is one object).
- Test unwind states only at the final place in the file: 0xe4bd0 is exact there and has a frame of 32 bytes too much in a file of its own (PROVEN).
- 0x6a6e0 (duke_base) needs no invented condition in the list check: the empty form fails with one exact number of inline functions in the headers and is exact with one to eight more (PROVEN).
