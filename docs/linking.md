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
- Which modules were built with `/YX`, tested on all accepted functions (2026-12-23): duke_base loses none of 6,334 and needs it for 0x86120 and 0xc6160 (STRONG: whole module);
  prism3d.exe loses 0xd6a0, 0xd820, 0x127c0 and 0x22000 with it (STRONG: built without); p3shared and the plugins show no difference in their code.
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
