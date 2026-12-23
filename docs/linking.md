# Linking whole modules

Matching functions one by one does not show unused data, the order of functions or the number of source files. Linking a whole module does.
`python -I tools/linkdll.py [-v] client` compiles and links `client.dll` with the original linker and compares the complete file.
`--force` also links modules with missing functions. That is a diagnosis, never a match. No order file is used, nothing is patched.

## State

| module | linked file, bytes that differ | units identical / all | what is left |
|---|---|---|---|
| client | 666 of 28672 (`.data` 0) | 2 / 2 and an empty one | removed functions of the first object, see below; no open function |
| input | 266 of 36864, all in the headers | 2 / 2 (whole.py reports the import part of `.rdata` as unexplained) | linker-made only: libraries of DirectX 8.1 (Rich header, and the headers move with it); no open function |
| pmd | `.data` 0, `.text` 38, `.reloc` 13, headers 10, `.rdata` 1870 | 5 / 5 (same remark) | debug information: the original has 4 debug directory entries (COFF, MISC, FPO, CodeView NB11), ours 3 without COFF; the CodeView data is the other 206 KB; no open function |
| skmod | 2057 of 45056 (`.data` 0, headers 0, Rich header and imports same) | 1 / 2 | 0x2f80 (4 bytes), places of `vec3_normalize` and `ci_unfix` |
| psm | only as a diagnosis | 0 / 3 | 0x4d10 (it alone uses 4 missing quaternion imports), place of 5 functions, name of the variable at 0xc5b0 |
| gl | only as a diagnosis | 2 / 3 | 0x2610, 0x3320 |
| dx8 | only as a diagnosis | 0 / 2 | 0x39c0; place of 9 functions; `d3d8.lib` of 8.1 |
| loaders | only as a diagnosis | 8 / 14 | 0x25e0; place of `ld_font_load`, `ld_bmp_unpack_rle`, `script_process` |
| ds8 | not possible yet | 0 / 9 | no open function, but the original has 2 objects: the 8 interface files belong into the DLL source as in the other modules; 3 names without address |
| p3shared | not yet | 56 / 104 (57 / 107 before cd_box, cd_mesh and cd_multi were joined with cd_object, which counted as identical alone) | 107 functions (26 KB); place of 14 units' functions, order of the interface variables (26 units) |
| prism3d | not yet | 16 / 59 | 13 functions; places 17 units, data 26, `.bss` 27 |
| duke_base | not yet | 237 / 314 (488,717 of 1,116,365 bytes) | 77 functions (67 KB); 25 units have every function and still differ: places 24, data 24, `.bss` 16 |

Counts of 2026-12-23, `tools/whole.py`. "Units with a place" are the objects that have code.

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
  8 functions lost without it (STRONG: both modules as a whole). prism3d.exe is mixed, see "/YX in prism3d.exe"; client, pmd and skmod have fewer misplaced functions with it; input, gl, dx8, loaders, psm and ds8 do not decide.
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
  Done: `cd_object.cpp` holds all four. No STRICT function was lost, the special `LIST_NO_CHECK` is gone, 0x5e10 is in the right object and 0x8c60 at its place. Still different there: the places of 0x5e10 and 0x79a0 in the
  object (too early and moved, the header code question above) and 12 bytes of `.data` between 0x46220 and 0x467b0, both as before.
- Test unwind states only at the final place in the file: 0xe4bd0 is exact there and has a frame of 32 bytes too much in a file of its own (PROVEN).
- 0x6a6e0 (duke_base) needs no invented condition in the list check: the empty form fails with one exact number of inline functions in the headers and is exact with one to eight more (PROVEN).

## Start-up code of static objects

The compiler makes up to four small functions for a static object: entry (`call` constructor, `jmp` registration), constructor call, registration with `atexit`, destructor call. The entries stand in the initializer table.

- Entries stand in the order of the definitions and in front of the ordinary functions of the unit; this gives the order of the definitions and, with the next function, the unit (PROVEN on 47 entries of prism3d). Reordered from
  that: rend_if, decal, net_file, net_loop, snd, particles_e, model_e.
- Objects that only their start-up code uses were found this way: a memory manager in net_udp (0x8ad1c), a manager and a list in rend_if (0xa0924, 0xa0914). Types PROVEN by the imported constructor or by the fields that are cleared, names ours.
- The seven variables of the listener in snd are one structure: they stand behind each other at 0xa1be0-0xa1c47 and have one entry (STRONG).
- `matrix_t` has no constructor: it is a member of a union in `r_stream_t` (PROVEN, CodeView). The five empty entries 0x1fc70-0x1fcf0 belong to rend_projection.
- OPEN: only one of these five is explained (`planes`). Four more objects with an empty constructor stood there; 56 bytes that nothing refers to (0xa0960-0xa0987, 0xa09e8-0xa09f7) fit them, but `vec3_t`, `vec4_t` and `rect_t`
  cannot be told apart. They are not in the source. 10 functions, 30 bytes.
- `wndproc.cpp` and `core_window.cpp` were one object: their variables alternate at 0xa2190-0xa21b0 and the entry of `client_rect` stands in front of `window_proc` (PROVEN). Done: `wndproc.cpp` holds both. Its 13 functions
  stand in the original order and nothing else is in the object. It is compiled with `/YX`, see "/YX in prism3d.exe". Open: the order of its `.bss`, which depends on the names of the variables, and those are ours.
- Left: adjustor thunks 0x158e0 (prism3d), 0x10550 and 0x17d70 (p3shared). They need the class with the second base whose table holds them.

## /YX in prism3d.exe

The former finding "prism3d was built without /YX" is withdrawn. What `/YX` changes is the moment at which the body of an inline function from a covered header is compiled. 57 of 60 units give the same code and order either way.

- `core_create_context_window` (0x26c10) reads `v->ext_value` again after a possible call of `cvar_t::get_string`. That method calls itself. Once its body has been compiled, the compiler knows that the call writes nothing and keeps the
  value. `core_register_window_class` in front of it uses `get_string` too, so without `/YX` the body stands between the two and the code differs (208 bytes). PROVEN by removal: without that use the function is exact in both modes.
  300 orders and additions of headers, other places of the prototype and fewer functions in front change nothing. With `/YX` it is exact from the point where the .pch covers `cmd.h`, which holds `get_string`. So in the original the
  body was delayed. STRONG: `/YX` for this unit; no other cause of a delay is known.
- The same delay elsewhere: the deleting destructor of `entity_proc_t` (0x1b280) and two functions of pml.cpp stand at their original places only if the headers are covered.
- Against it, with our headers: `find_contacts` (0xf790) breaks as soon as `physics.h` is covered, `snd_restart` (0x22000) as soon as `cmd.h` is covered. Both are exact if those headers are not covered.
- HYPOTHESIS that explains all: the whole project used `/YX` with one .pch like the DLLs, and snd.cpp and physics.cpp found a .pch that covered less, or their headers hold other inline code than ours. Which one is not known.

Configuration: `-YX` is set for `wndproc.cpp` only, as a flag of the unit. It reproduces the bytes; it is not proof of the original project settings. The other units stay without it, because it proves nothing there and breaks two functions.

## Methods of p3_math.h

41 inline methods that CodeView names had no body in this header. 35 have one now: 6 of `rect_t` (4 of them from code that uses them), the others ours, as no known code calls them. The register ties of 0x6a6e0, 0x86d00, 0xd0bc0, 0x40b0 and 0x6cb0 depend on what stands in this header: with all 41 bodies some of them break, with
several different sets of 35 all are exact. So at least one body has the wrong form (STRONG); which one is not known. `axis_length` with three local variables fits better than any form without.
The bodies brought duke_base from 227 to 237 identical units.
