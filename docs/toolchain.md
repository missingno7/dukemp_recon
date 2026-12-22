# Toolchain and target

**Target:** the GOG 1.0.1 installation in `assets/gog` (pins: `config/oracles.json`, checked by `python -I tools/pelib.py`).
It is the official 1.0.1 patch plus CD copies of five unpatched DLLs. `duke_base.dll` carries 74 bytes edited by GOG after linking
(call at 0x969b replaced by nops, `jne`→`je` at 0xe0f2f, a text stamp in the slack of `.reloc`). The two functions concerned are compared with the
unedited 1.0.1 bytes through `pelib.compiled` and always reported as `EDITED BY GOG`. Every other build is reference evidence (`config/builds.json`).

| Fact | Level | Evidence |
|---|---|---|
| Visual C++ 6.0 SP5 + Processor Pack, C++ front end 12.0.8964, back end 12.0.9044 | PROVEN | Rich records (all first-party objects are product 49, build 9044); `S_COMPILE2` in pmd's CodeView |
| LINK 6.00.8447, identical-code folding on | PROVEN | Rich, linker version; 139 surplus p3shared export names on shared addresses |
| `/O2 /G6 /MD` for the DLLs | PROVEN per module by strict functions | `python -I tools/verify.py --report` |
| `/G6` | PROVEN | machine=6 in CodeView; scheduling differences under `/G5` |
| `prism3d.exe`, `dukenukemmp.exe`, `ogg.dll`: static LIBCMT of SP5 | PROVEN | `tools/libident.py`: whole library sections, all fixups; SP5 fits most bytes |
| `granny.dll`: single-threaded LIBC | PROVEN | same |
| `/GX` where functions own objects with destructors | PROVEN | FuncInfo records; strict EH functions |
| DirectX 8.0 SDK headers ahead of VC98's | STRONG | imported signatures; DX8.1 `dxerr8.lib` text in ds8 |

Compiler: `C:\tools\msvc6_sp5_pp`, pinned by hash in `config/toolchain.json`, checked by `cc.check()`. Use `-O2` spelling in Git Bash.
Facts about the source form learned from the builds are in [idioms.md](idioms.md).

## Second witness: p3builder.exe
The CD's `goodies/editor` directory has `p3builder.exe` (linked 2002-05-01), an **unoptimized** (`/Od /G6`) build of the engine sources: 480 p3shared names
(54,937 bytes of the target's p3shared) and 41 prism3d names (2,961 bytes). Inline helpers are called there instead of being expanded, locals keep their declaration order.
`python -I tools/second.py FILE.cpp` compiles the same source with `/Od` and compares. Agreement in both builds is the best evidence of authentic source;
it is reported separately and never replaces STRICT. It does not cover duke_base.

## prism3d.exe: `-O2 -G6 -Op -MT`

Measured on 467 functions, one option changed at a time; 459 are equal with these options.

| Option | Level | Observation |
|---|---|---|
| `-Op` | STRONG | Without it 13 float functions are lost and none gained: `sqrt` and `fabs` are called, not inlined |
| `-G6` | STRONG | `-G5` and `-GB` keep only 212 |
| `-MT` | STRONG | `-MD` loses 37 functions with C runtime calls |
| no `-GX` | STRONG, by a probe | `0x21d90` creates an object with a constructor and has no exception frame. No matched function decides it yet |
| `-O1`, `-Oy-` | NEGATIVE | 86 and 97 equal |
