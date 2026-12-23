# Findings of the reconnaissance and pilot (2026-12-22)

Target: the GOG 1.0.1 build, 12 first-party modules, 12,337 functions and compiler fragments, 1,644,186 bytes. Current numbers are in the README; this page keeps the conclusions and their basis.

## Answers

**Toolchain (PROVEN).** Visual C++ 6.0 SP5 with the Processor Pack, LINK 6.00.8447, identical-code folding. DLLs `-O2 -G6 -MD`, `-GX` where objects have destructors; `prism3d.exe`, `input.dll` and
`loaders.dll` also `-Op`; `prism3d.exe` `-MT`. Six assembler files of `p3shared.dll` come from NASM (STRONG). Details: [toolchain.md](toolchain.md).

**Debug symbols.** No PDB or MAP for the game exists in any build we could obtain. `pmd.dll` still carries its CodeView and COFF data: function names, 234 types, compiler options. The same is true of
`pmd.dll` in *Hard Truck: 18 Wheels of Steel*, which added two function names. The iPhone port and all other builds are stripped. Search record: [builds_search.md](builds_search.md).

**Strongest other builds.**
1. `p3builder.exe` from the CD: the engine compiled without optimization, covering 480 p3shared and 41 prism3d functions. Best witness for what the source really looked like. Not for game code.
2. The unedited official 1.0.1 patch: shows the 74 bytes GOG changed.
3. The European CD version and the demo: same code mostly, useful to find data and boundaries.
4. *18 Wheels of Steel* (July 2002): about 857 of 1,069 comparable p3shared and 577 of 773 prism3d functions have equal code. Same source, few new names.

**Names.** 1,947 different exported names, 1,450 with a complete C++ signature. 273 registered entity classes, 414 virtual tables, 762 named properties in 154 classes.
No source gives names for the game's private members, functions and virtual slots. These stay `field_*`, `sub_*`, `vf_*` until their meaning is clear, and any better name will be ours.

**Automatic reconstruction.** All interface code between modules (38.8 KB) and most class scaffolding of the game: properties, factories, constructors, destructors, registration and short methods without loops.
It gave about 200 KB of duke_base. Improving the translator might add 100-150 KB (estimate).

**Third-party code.** `ogg.dll`, `vorbis.dll` and `vorbisfile.dll` rebuild completely from public source; only two time stamps differ. zlib and Independent JPEG Group parts in p3shared. Granny (`granny.dll`) is a closed
library and not a target.

**Assembly.** 91 functions in the six NASM files and three inline helpers. The gate proves the origin of each from the original bytes and refuses C++ dressed up as assembly.

## Matching rates

| Test | Functions | First attempt | In the end |
|---|---|---|---|
| Set aside before the pilot, 26-579 bytes, only machine code allowed | 35 | 16 same code | 32 same code |
| The same functions with all project knowledge | 35 | 24 same code | 34 strict |
| Random sample of unmatched functions, 314-2,061 bytes, all project knowledge | 16 | 1 same code | 12 strict, 77 % of the bytes; 13 after the compiler rules were known |
| Random sample of vector-heavy functions, 152-534 bytes, with the compiler rules | 11 | 0 | 9 with equal bytes; 8 accepted |

"Same code" means equal bytes apart from relocated addresses. Limits of these tests:
- The two arms were run by separate workers of the same kind, once each. The difference between 32 and 34 is within chance; the difference in first attempts (16 to 24) is the useful signal.
- 16 functions give a wide range for the large ones: about 50-90 % (95 %).
- The sample is almost all duke_base. No function over 2,100 bytes was tried. 13 functions of more than 3,000 bytes (61.8 KB) remain, the largest with 6,936 bytes.

**The compiler rules.** When the compiler expands or calls an inline function, and how it orders stack slots, is known exactly now ([idioms.md](idioms.md)). `tools/inl.py` and `tools/slots.py` show its decisions.
144 game functions contain calls that this rule explains. One of the eleven needed a statement without visible effect whose content is a guess, so it is not accepted.

**What fails.** Vector mathematics, mainly the order of float operations; the rules for it are only partly known. Straight-line code of 1,500 to 2,000 bytes
matched in 4 to 13 compiles, so size alone is not the obstacle. **What helps most:** correct member types and structure layouts, then finished sibling functions, then `p3builder.exe` for the engine.

## Is a near-complete match realistic?

Yes for 90 % or more of the bytes (STRONG, extrapolated from the tests above). Close to 100 % is plausible but not shown: it depends on the vector-heavy functions and the few very large ones. MDK (99.8 % of 524 KB) and
Blood II (100 % of 2.39 MB engine and game code) got there with the same methods (MDK with the Watcom compiler).

| Project | First-party code | Relative to Duke |
|---|---|---|
| Duke Nukem: Manhattan Project | 1.64 MB | 1 |
| Blood II | 2.39 MB | 1.45 |
| MDK | 0.52 MB | 0.32 |
| Ignition | about 0.44 MB | 0.27 |

Matching functions is not the whole goal. A linked module also shows unused data, function order and file structure ([linking.md](linking.md)), and readable names need separate work.

## dukemp_recomp as a behavioural reference

It runs translated original machine code of the European **CD** version, not of our GOG target, and has harnesses that compare single functions with original x86 execution.
- Useful: to find out what a function does (record inputs and outputs while the game runs), to test names and meanings, and to compare our C++ with the original on many inputs where code does not match yet.
- Not useful as proof of a match. A strict match already implies equal behaviour of the function; agreement in tests does not imply a match.
- Function addresses differ between the versions. `db/correspond_*__cd_p101.json` maps them.
- Replacing a single original DLL by a rebuilt one in a separate installation is feasible once a module links completely. `client.dll` is the first candidate: all its functions match, and the linked file differs only in addresses and header fields. Not tried.

## Open

- Private names of the game code (above).
- A preview, beta or press build of the PC game would help most. None is known to be freely available. ModDB refused automated access and was not inspected.
- The two source files of `client.dll` that leave almost no trace: [linking.md](linking.md). The place of `operator delete` is explained (automatic precompiled headers).
- dx8, input and ds8 were built with the DirectX 8.1 SDK (`C:/tools/dx81sdk`, source and hash in its PROVENANCE.md).
- Near misses: 0xc81c0, 0x35120, 0x7b730, 0x8cca0 (10 bytes differ), 0x96070, 0xb8700, 0x3f190.
