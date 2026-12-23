# Standalone build

`python -I tools/build.py` compiles and links every module of the game from our source: `prism3d.exe`, `p3shared.dll`, `duke_base.dll`, client, ds8, dx8, gl, input, loaders, pmd, psm, skmod, and
ogg, vorbis, vorbisfile from the archives of Xiph.Org. A clean run takes about 15 seconds, a second one 5 (objects are kept by the hash of everything they depend on). Nothing is executed.

- Result: `build/standalone/game/`, the layout of the installation, only the files we built. `build/standalone/work/<module>/` has objects, map, link log and import library.
- `python -I tools/build.py MODULE...` builds these and what they import. `--force` links with undefined names; that is a diagnosis and gives exit code 1.
- `python -I tools/buildcheck.py [MODULE...]` compares the result with `assets/gog`. Only this script reads the originals, the build does not.
- `config/link.json` holds the order of the objects, libraries, options and place of each module. When units change, `build.py` says that it is not up to date;
  `build.py --order MODULE` prints the order the original shows (`tools/whole.py`).

State 2026-12-23: all 12 modules link without undefined names and without a linker warning. Every import of all 15 files is exported by another of our modules, by a system DLL or is one of the 52 names of `granny.dll`.
**The result has not been run.**

## What is not from our source

| what | where it comes from |
|---|---|
| `granny.dll` | RAD Game Tools, no source. The import library for skmod is made from the names in our skmod object. To run the game the original DLL is needed |
| C runtime, Windows and DirectX libraries | the pinned toolchain; DirectX is 8.0, the original used the libraries of 8.1 for dx8, input, ds8 |
| ogg, vorbis, vorbisfile | public source, as in `tools/libsrc.py` |
| resources of `prism3d.exe` | missing, see below |
| game data, `DukeNukemMP.exe` (launcher) | not part of the build |

## Functions that do not match

They work in the build but count nowhere. Those that are not in `src/` come from an overlay: one file per function in `near/` (or `--near DIR`), with the comment lines `// unit: src/...` and
`// before: <line of the unit>`. The script puts them into a copy of the unit and lists them. When the function gets into `src/`, the overlay file has to go.

| function | bytes that differ | behaviour |
|---|---|---|
| duke_base 0x94c50, 0x49650, 0xfd4e0 | 1, 2, 3 | same instructions; base and index of an address change places |
| duke_base 0x9fd20 | 4 of 1230 | same instructions; two register loads change places |
| duke_base 0x3f7d0 | 9 of 710 | same instructions; one `lea` stands an instruction earlier |
| duke_base 0x89a40, 0xd3710 | 4 each | same instructions; order of the float sum in a length and a dot product, the last bit may differ |
| duke_base 0x10ce10 | 22 of 2286 | same instructions; operand order of a dot product, a length and addresses, one scratch register; the last bit may differ |
| p3shared 0x206a0 | 9 of 4276 | same instructions; other scratch registers |
| psm 0x4d10 | about 1500 of 1799 | registers, frame and unrolling differ, length 1664. Read line by line against the original: same calls, arguments, allocations, frame wrap and matrix order. The least certain one |
| in `src/`: p3shared 0xc270, 0x14c70, prism3d 0xda40, skmod 0x2f80 | 1, 4, 14, 4 | operand order, in 0xda40 the order of a float sum |

duke_base 0x53600 (`weapon_anim_set_t::find_id`) is in `src/` and differs only in two relocated addresses; the check does not accept it because its table of names is not bound.

## Differences to the originals

Numbers are bytes outside the time stamps. One function at another place moves every address behind it, so large numbers mean order, not other code. For all modules: exports and ordinals, imports, base address, stack and subsystem are the same;
`buildcheck.py` follows the references of all accepted functions in both files, and finds them with the same bytes in ours.

| module | bytes that differ / size | why |
|---|---|---|
| ogg, vorbis, vorbisfile | 0 | identical |
| input | 266 / 36864 | headers: DirectX libraries of 8.0 |
| client | 666 / 28672 | trace of removed functions, see docs/linking.md |
| skmod | 2287 / 45056 | 0x2f80, place of 2 functions |
| loaders | 5046 / 49152 | place of 3 functions |
| psm | 15801 / 57344 | 0x4d10, place of 4 functions |
| dx8 | 16019 / 53248 | place of 9 functions, import library of 8.1 |
| gl | 26791 / 61440 | place of 2 functions; 0x3d00 and 0x5130 are one function in ours |
| ds8 | 34593 / 69632, ours 49152 | `DXGetErrorString8A` of 8.1 is 4392 bytes of code longer and knows more error texts. `.data` agrees completely |
| pmd | 40941 / 290048, ours 84208 | 206 KB of debug data in the original |
| prism3d | 188934 / 487424, ours 479232 | no resources; order, `.data` 0x140 bytes shorter |
| p3shared | 265393 / 327680 | order, `.data` 0x84 bytes shorter |
| duke_base | 1441093 / 1769472 | order, `.data` 0x58 bytes shorter (among them an unreferenced table of 2 pointers before 0x15e350) |

GOG changed 74 bytes of `duke_base.dll` after linking (docs/toolchain.md): a removed call at 0x969b and the jump at 0xe0f2f, which switches off the CD check. Ours is the unedited 1.0.1, so the built game asks for the CD as the release of 2002 did.

`buildcheck.py` also lists 22 "initial value" lines (duke_base 15, p3shared 5, ds8 1, prism3d 1). All were looked at on 2026-12-23 and none is a wrong value: the comparison runs from one known address to the next, so it
passes the end of a string or table and meets what stands behind it, which is moved in ours (0x15e328: the table of 2 pointers; 0x47210 to 0x47230: a pointer variable behind one word of padding; 0x4336d: the key table, moved by 32 bytes).

A build in a copy of the repository without `assets/` gives the same files: only the time stamps differ, and in pmd.dll the path of p3shared.lib in its debug record.

`dx8_device_t::start_mode` reads `address_modes[P_REPEAT]`, entry 51 of a table of 2 (a slip of the original). The value it finds is text of a cvar name; it now is the same in ours, as the tables stand in the original order.

## Resources of prism3d.exe

No other module of the game has any. Language 1029 (Czech). Nothing was copied.

| type | id | bytes | |
|---|---|---|---|
| cursor | 4, in group 1 | 308 | 32 x 32, 1 bit |
| icon | 1 and 2, in group 1 | 744, 2216 | 32 x 32, 4 and 8 bits |
| icon | 3, in group 2 | 744 | 32 x 32, 4 bits |
| string table | 1 | 60 | not used: the program imports no `LoadString` |

`core_register_window_class` loads icon 1 and cursor 1. Without the resources it gets 0: the window has the default icon and the class no cursor. There is no version block.
