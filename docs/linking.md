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
| gl | 26791 of 61440 bytes differ, exports, imports and size same (docs/build.md) | 2 / 3 | no open function; place of 2 functions; 0x3d00 and 0x5130 became one function |
| dx8 | 16019 of 53248 bytes differ, exports, imports and size same (docs/build.md) | 0 / 2 | no open function; place of 9 functions; `d3d8.lib` of 8.1 |
| loaders | 5046 of 49152 bytes differ, exports, imports and size same (docs/build.md) | 10 / 14 | no open function; place of `ld_font_load`, `ld_bmp_unpack_rle`, `script_process` |
| ds8 | 49152 of 69632 bytes long, `.data` 0 bytes different (docs/build.md) | see `whole.py` | no open function; 2 objects like the original since the interface files are in `ds8_dll.cpp`; `dxerr8.lib` of DirectX 8.1: its DXGetErrorString8A has 4392 bytes and 425 relocations more than that of 8.0, exactly the missing relocations |
| p3shared | diagnosis: 327680 of 327680 bytes long, 46 imports same, Rich header same but for the number of C++ objects (95, original 115) | 74 / 95 (79,649 of 192,483 bytes of `.text`) | 0xc270 (1 byte), 0x14c70 (4), 0x206a0 (9); cpu and cpuid perhaps one file; places of 0x5e10, 0x18850, 0x218a0; `.bss` 13 units (names of ours) |
| prism3d | diagnosis: 479232 of 487424 bytes long (the resource section is missing), 364 imports same, Rich header same but for 63 C++ objects (original 65), the resource and the import counter | 33 / 63 (34,314 of 145,768 bytes), counted with the relocations of our objects; `whole.py` itself says 19, see "Two whole modules" | 0xda40 (14 bytes), 0x1f8f0, 4 functions of server, 5 of pml at another place, 10 functions of static objects, `.bss` 28 units (names of ours) |
| duke_base | not yet | 279 / 315 (717,611 of 1,116,365 bytes) | 9 functions (9,194 bytes); 36 units left, a unit can have several causes: places 15, `.bss` 11, open 9, data 7, extra 1 |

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
- 0x158e0 (prism3d) is `core_t::handler`, 0x10550 and 0x17d70 (p3shared) are `object_e::force_clear` and `clear_delta` (exported names). They are ordinary methods, not adjustor thunks as this file said before.

## /YX in prism3d.exe

The former finding "prism3d was built without /YX" is withdrawn. What `/YX` changes is the moment at which the body of an inline function from a covered header is compiled. See the end of the section for the units that differ.

- `core_create_context_window` (0x26c10) reads `v->ext_value` again after a possible call of `cvar_t::get_string`. That method calls itself. Once its body has been compiled, the compiler knows that the call writes nothing and keeps the
  value. `core_register_window_class` in front of it uses `get_string` too, so without `/YX` the body stands between the two and the code differs (208 bytes). PROVEN by removal: without that use the function is exact in both modes.
  300 orders and additions of headers, other places of the prototype and fewer functions in front change nothing. With `/YX` it is exact from the point where the .pch covers `cmd.h`, which holds `get_string`. So in the original the
  body was delayed. STRONG: `/YX` for this unit; no other cause of a delay is known.
- Tested on every other unit after the functions stand in the original order (lane LINK3): with `/YX` cvar (place of 0x6740), physics (0xeb00, 6 bytes, and the place of 0xf1b0) and snd_device (`snd_restart`, 54 bytes) get worse, pml gets
  better (4 misplaced functions instead of 6), all others are the same. 0x1b280 is right either way and no longer a sign. `find_contacts` (0xf790) is exact either way now and no longer counter-evidence.
- Number of covered headers, tested one by one: cvar and `snd_restart` are right only if `cmd.h` is **not** covered, wndproc only if `cmd.h` **is** covered, physics only if `physics.h` is not covered. 142 other orders of the
  includes of cvar, snd and physics change nothing. NEGATIVE: "every unit covers all of its own headers". HYPOTHESIS, not decided: one shared .pch that covers less for these three (for example an empty one), or other
  inline code in `cmd.h` and `physics.h`.

Configuration: `-YX` is set for `wndproc.cpp` only, as a flag of the unit. It reproduces the bytes; it is not proof of the original project settings. The other units stay without it, because it proves nothing there and breaks three units.

## Two whole modules: p3shared.dll and prism3d.exe (lane LINK3, 2026-12-23)

Before: p3shared 59 of 105 units identical (51,924 bytes), prism3d 16 of 59 (11,087 bytes; 24 and 18,681 with the corrected reading below). After: see the table. What explained the differences, by evidence:

Order of functions
- A `static` function is compiled behind its first caller, a non-static one at its place in the source (PROVEN by many units). Most misplaced functions were `static` only in our text.
- An exported inline function is emitted by every object whose headers hold its class, the linker keeps the first. So the place of the kept copy names the first object that includes the class: one header per class for vec3, matrix and
  the entities (STRONG), for the other classes of the former `p3_math.h` HYPOTHESIS. All 57 exported empty or one-line functions are defined in their classes.
- `operator delete` (0x1000) belongs to accel, in front of all its functions. That place results if a line of code stands between `p3_accel.h` and the heap header, so that `/YX` does not cover the latter (STRONG). Which line is unknown;
  a declaration made up for it is not in the source, so the operator stands behind `set` here.
- NEGATIVE: 36 other places of `operator-` in `vec3_t` do not move 0x5e10. Orders and coverage of the includes do not move the functions of server and rend_if.

Number of source files. Three independent signs: `.bss` holds one object's variables in one block in the order of the name hash; a `.data` variable behind strings of earlier functions belongs to another object; the order of `.text`.
- PROVEN, two files each: messages = log + messages, rend_cache = rend_cache + rend_fog, snd = snd + snd_device (both signs at the same cut), cmd = cdl + cmd (`.bss`); trig = trig + util_math, vector = vector + vector_def (`.bss`).
  File names: ours. HYPOTHESIS: hw is two files as well. NEGATIVE: physics is one (split, `find_slides` goes from 14 to 1251 bytes).
- PROVEN: p3shared.cpp includes the 14 interface files `vexgen/*_if.cpp`, one object. The order of the headers, read from `.bss`: sys snd snd2 vfs cdl cmd cvar mm ci tmr rend spawn message inp impulse srv decal process phys; all but the
  variables with names of ours are at the original address.
- HYPOTHESIS: cpu and cpuid are one file (for it: order of `.text` caps, cpuid, trampoline; order of `.bss` caps, trampoline, cpuid) with `#pragma optimize` around the cpuid part.
  Tested on 2026-12-23 with all ten functions, 9 settings of the file and 7 forms of the pragma (`"tg"`, `"g"`, `""`, each also with `"s"` on, `#pragma function(strcmp)`): nine functions are exact, `identify_name` (0x97ff) never is.
  The original calls `strcmp` and expands `v_strncpy0`; with `"tg"` off it is the other way round for `strcmp` (1157 bytes differ), with `#pragma function(strcmp)` 92 bytes differ. Two files with `-Od -Os -Ob1` for cpuid are exact, so the source keeps two.
  (An earlier note here said that all functions are exact with the pragma; that was wrong.)
- Rich header: 115 C++ objects in p3shared, 95 here; 65 in prism3d, 63 here. So 20 and 2 files are still joined with others, or left no trace (PROVEN count, places unknown). The 7 assembler objects agree.

Data
- The 51 exported pointers to processor routines are defined in cpu, map_patch, matrix, mbio, rgb_stream, trig, util_math and vector_def; every offset agrees (PROVEN; mbio is a guess, it holds one pointer only).
- `light_envelope_name` is an exported name (PROVEN), its file light.cpp a guess. `cpu_unknown` and the unused defaults in front of the log name of winmain (0x704b8: "data", "ds8", "prism3d.cfg"): bytes PROVEN, names and structure ours.
- `snd_device`, `wm_lock` and `cursor_pos` belong to winmain and wndproc by their place in `.bss`. wm.cpp uses the client interface under its real names.
- `accel_mm`, `force_mm`: 4,032 pairs of names tried against both slots, none fits (NEGATIVE).

C library
- The Rich header counts 6 old names in p3shared, and exactly 6 of its imports have one: `stricmp strlwr mkdir rmdir filelength fileno` (PROVEN). prism3d has one; `putenv` is a guess, `stricmp` is as possible.
- With the profile of the program for `client_if.cpp` the 364 imports of prism3d are the same as in the original.

Folding (`/opt:icf`)
- Inline functions fold only with inline ones, others only with others (PROVEN). The copy that stays is not always that of the first object: `net_udp_t::connect` stays and not that of net_file, `sound_destroy` and not `pool_nop` of rend_if.
  HYPOTHESIS: it depends on the whole set of functions, so it comes right last. Most shifts of 16 bytes in the linked prism3d are of this kind.

Faults of our tools (not changed): prism3d.exe has no base relocations, so `datamap.py` and `whole.py` take every address in its `.data` for a difference. With the relocations of our own objects 14 more units are identical.
`linkdll.py` does not know the two modules; the links above were made with a private script (in `build/x/flink.py` of the lane, open functions as near texts), without an order file.

Unmatched text in `src/`, because exact functions need it: `find_slides` 0xda40 (14 bytes) and `light_e::luminate` 0x14c70 (4 bytes). Neither counts as matched.
The changed symbol numbers moved none of the open functions: 0xda40 14 bytes, 0x14c70 4, 0xc270 1, 0x206a0 9, as before.

## Methods of p3_math.h

41 inline methods that CodeView names had no body in this header. 35 have one now: 6 of `rect_t` (4 of them from code that uses them), the others ours, as no known code calls them. The register ties of 0x6a6e0, 0x86d00, 0xd0bc0, 0x40b0 and 0x6cb0 depend on what stands in this header: with all 41 bodies some of them break, with
several different sets of 35 all are exact. So at least one body has the wrong form (STRONG); which one is not known. `axis_length` with three local variables fits better than any form without.
The bodies brought duke_base from 227 to 237 identical units.

## duke_base.dll as a whole module (lane LINK4, 2026-12-23)

Before 264 of 314 units identical (603,233 bytes), after 279 of 315 (717,611). `python -I tools/whole.py -v duke_base` lists the rest.

When `/YX` emits an inline body
- Every function body has a position in the intermediate stream of the compiler (option `-Bk` keeps the files). An inline body of a covered header is emitted when the position of the source passes the position that the body has in the
  headers, but not before its first use (PROVEN with synthetic files and the `gl` records). About 63 units for a function and 14 for a simple statement; declarations, classes, enums and macros cost next to nothing.
- So every inline function that the linker kept gives an interval for its place in the original headers. In the same units, for the vectors: free `vec3_dot` <= 17918, `vec3_dist_squared` <= 20414, `vec3_sub` 17669-20774;
  `addm`, `subm`, `scaled_subm` 20414-21862; `scaled_addm` >= 23320; `+=` and `dist` >= 26810; `operator-` 36883-38715; `operator*` and `*=` or `mul` 37655-38995; `length` 37760-42017; `dist_squared` 43796-49287.
  Ours stand at 8,000 to 24,000, the free helpers last. STRONG: the free helpers stood in front of the methods and the methods were not defined in the order of the class; 12,000 to 28,000 units of inline code are missing in
  front of them. Its contents are unknown. A header with that order puts map_e in order and one function of decal_wrap_e, and loses 0x86120: not adopted.
- Order of inline overrides inside a class = order of their definitions in the class (PROVEN: key_hole_e, class_12c940, boss_queenroach_e, actor_debris_e, boss_porkchopper_e, actor_proj_fm_bolt_e).
- Order of the includes: boss_queenroach_e and actor_proj_plasma_e are in order, monst_gatoroid, boss_porkchopper_e and boss_mechnukem_head_e better, if the header of the class is the last include. HYPOTHESIS as a habit of the authors: over all
  units it changes nothing in 253, helps 4 and harms 4. game_dll is in order with `<windows.h>` first.

Data
- `.bss`: variables with an initializer of zero stand behind the hashed ones in the order of the source. That decides which statics had `= 0` (PROVEN: boss_mechnukem_head_e, actor_weap_base_e, game_track_e; partly game_module, input_history_t).
- The hash of a long name depends on its last 16 characters or so (STRONG, by trial). For a static in a function these belong to the function and the type, so other names for such a variable cannot correct its place.
- The three animation sets of actor_player_e have the original order with the names of their blocks in player.def: `player_anims`, `player_anims_add`, `player_anims_pain` (STRONG).
- `weapon_ammo` has ten elements, not eight: `weapon_shot_ammo` begins 40 bytes behind it (STRONG).
- Pointers that no code reads: 0x16f948 `"debri_system"`, 0x1734bc a second `"~~quick_save_point"` (PROVEN as data, names ours).
- `delay_list_t` (0xeb880-0xebdf0) is an object of its own: its header pointers stand at 0x178584, behind the strings of game_state and in front of the .data of juke_box_e_178668, which is aligned to 8 (STRONG). 316 of 318 objects are known now.
- 0x15e350, 8 bytes, `"state"` and `"save"`: the .data of an object between actor_proj_base_e and actor_proj_bullet_e of which no function is left (STRONG). It has no source file: nothing else is known, and `whole.py` places units by their code only.
- `compare_hits` (0x3ad70) is one function that monst_pigoid uses too. LINK keeps a `static` copy in each object, and one with another external name would stand in monst_pigoid (PROVEN by trial links).

Open functions: 0x89a40, 0xd3710, 0x94c50, 0x49650, 0xfd4e0, 0x3f7d0 do not react to anything in front of them: declarations, up to 660 inline functions, up to 96 emitted functions, order of the vector header, `-Zi` (NEGATIVE). 0x9fd20 only changes
between 4 and 9 bytes. 0x10ce10 (22 bytes) ignores 100 declarations and `-Zi` and gets worse with 60 inline functions in front (26). Only the text of the function or the bodies of the inline functions that it expands can decide them. 586 forms of the vector methods were tried on seven of them: `operator-` with `v[i]` makes 0x89a40 equal, but
0xd3710 and 0xfd4e0 far worse, and it costs 59 accepted functions. No form helps two of them.
