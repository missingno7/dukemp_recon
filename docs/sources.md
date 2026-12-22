# Code available from released source or libraries

Reproduce: `python -I tools/libsrc.py` (3 s; `--bisect` 35 s). Downloads: `research/sources/<name>/`, not tracked; the tool pins their SHA-256.
Original = GOG build. "Equal" = all bytes of the extent equal with relocated fields masked and the same relocation offsets; "bound" = every
relocation also resolved to a proven target. The register of what may be linked or copied is the last column of the first table.

| Module, code | Origin | Level | Equal | Compiler, flags | Use |
|---|---|---|---|---|---|
| ogg.dll, whole file | libogg 1.0rc3 | PROVEN | 48/48 own functions, 4793 B; file identical | VC6 SP5 **without** PP; `/MT /O2 /GX /YX` | build from source |
| vorbis.dll, whole file | libvorbis 1.0rc3, source state just before the release | PROVEN | 203/203, 73508 B; file identical | same, `/MD` | build from source |
| vorbisfile.dll, whole file | same | PROVEN | 40/40, 8258 B; file identical | same, `/MD /D_WIN32` | build from source |
| ds8 `0x4286` DXGetErrorString8A | DirectX 8.1 SDK `DxErr8.lib` | PROVEN, bound | 10638 B, 958 relocations, 13536 B of strings | object file, compiler id 0x1d23da | link the library (no source released) |
| p3shared inflate tables, 5 functions | zlib 1.1.x `inftrees.c` | PROVEN | 1745 B | SP5+PP; `/O2 /G6 /MD` | adapt source, keep notice |
| p3shared `0x12610` jpeg_init | IJG `jdmaster.c`, `jdcolor.c` | PROVEN | 344 B | same | adapt source, keep notice |
| p3shared `0x13400` IDCT | IJG v6a or older `jidctint.c` | STRONG | not equal: 1506 against 1504 B | same | both passes from source, loop open |
| p3shared `0x30ca0` SSE inverse | Intel AP-928 listing | STRONG | not equal: 622 against 567 B | same | reference only |

"File identical" masks the COFF time stamp, the export directory time stamp and the PE checksum, nothing else.

## Xiph DLLs

- Release (PROVEN): ogg 1.0rc3; vorbis repository state 2496ee460f to c7ee9e381e (23 to 31 December 2001). The two give the same file. The released
  rc3 (b09d95f2ae) differs in 2 bytes, the date in the vendor string (original: 20011217). The DLLs were linked 2001-12-31.
- vorbis.dll, masked-equal functions of 203 by revision: 1.0rc2 138, 242f9d2a49 187, 51b21ae555 191, d594bdea8b 195, 669884bb7b 196,
  e825a4e82b 202, then all. 1.0 does not link with this export list. vorbisfile is identical from 242f9d2a49 on and cannot date the build.
  ogg e92c722f79 is identical too; 7050eef652 no longer has the exported Huffman functions.
- Compiler: RTM, SP3, SP4 and SP6 give the same own code but 38 to 244 other bytes in vorbis and vorbisfile (ogg more: its static CRT differs). With the
  Processor Pack only 77 of 203 vorbis functions are equal. So these DLLs come from another installation than the game modules.
- `/YX` is needed: without it the function order in envelope.obj changes and 94 of 203 functions stay in place.
- LINK needs the VS6 SP4 `msvcrt.dll` as its host CRT, or import thunk order and the ICF survivors differ (its `qsort`).
- Names: 529 symbols from the LINK maps in `build/workers/SOURCES/names.json` (source: library).

## p3shared inflate (corrects the census: not a custom inflate)

- Equal: `0x2e450` huft_build 1192, `0x2f330` inflate_trees_bits 84, `0x2f390` inflate_trees_dynamic 190, `0x2e360` z_inflate_global_init 237,
  `0x2ef80` inflate_codes_new 42. The body of huft_build is unchanged zlib text; the four small ones are our adaptation (inferred).
  Tables cplens, cplext, cpdist, cpdext equal. Still open: addresses of huft_build and of the five `fixed_*` variables are consistent, not independently proven.
- 1.1.3 and 1.1.4 give the same bytes here, because every error code is -22. 1.0.4 is untested (its text did not compile in this harness).
- Rewritten by the developers with their own state struct and Linux-style error numbers (-11, -22, -28), following infblock.c, infcodes.c and inflate.c:
  `0x2e900` (1656 B), `0x2efb0` (892), `0x2f4f0` (444), `0x2f450`, `0x2f480`, `0x2f4b0`. HYPOTHESIS as to source; not compiled.

## p3shared JPEG (corrects the census: not wholly custom)

- jpeg_init: range limit table and YCC tables are IJG text (v6a and v6b give the same bytes). 11 external symbols consistent, addresses open.
- IDCT `0x13400`: v6a text gives instruction similarity 0.92 (best loop variant tried 0.94), v6b 0.34. v6b changed the zero test, so v6b is excluded.
  Both passes agree; the differences are in the block loop. v5 and v6 are untested.
- Own code: marker parser `0x12850` to `0x12d70`, 64K Huffman lookup, scan decoder `0x12fa0`, colour conversion `0x13ab0`.

## p3shared SIMD, CPU detection, small routines

- SSE inverse: same register allocation and order as the AP-928 intrinsics through the core; frame and dead instructions differ. Probably compiler output turned
  into inline assembly (HYPOTHESIS).
- 3DNow! inverse `0x30ee0`, `0x312b0`, matrix products `0x2fbc0` to `0x300b0` and vector routines: not compared, see leads.
- `0x9726`, `0x97ff`: NEGATIVE, two of the CPU name strings in GitHub code search, no hit.
- randomizer_t::rand `0x23250` is the Microsoft CRT generator (214013, 2531011) scaled to float (PROVEN by constants). crc32 uses the standard reflected table,
  crc16 is polynomial 0x1021, crc8 is 7, adler32 is a plain byte loop unlike zlib's. All too small and generic to assign to a source.
- No MD5, SHA-1, Mersenne Twister, Jenkins, FNV or Blowfish constants in any of the 17 modules (NEGATIVE, one constant pattern each).

## Negatives

- DirectX 8.0 SDK samples: 199 of 304 source files compiled (`/O2 /G6 /MD`, with and without `/GX`), about 4100 functions compared with every own function of 24 bytes or
  more in the game modules, launcher and granny. Only compiler helpers and trivial constructors or destructors agree. No sample code in dx8, ds8, input or gl.
  105 files did not compile (MFC and ATL headers, others), so they are untested. The 8.1 samples are untested.
- DirectX 8.0 `d3dx8.lib`, `d3dx.lib`: only generic vector operators and dot products agree. D3DX is not linked.
- The 8.0 `dxerr8.lib` is not the one used: other signatures, 6246 B of code.
- gl: strings show an own loader over a function table; no public loader compared.
- dukenukemmp: MFC and CRT are library code; the other 44 functions (9387 B) are a dialog application. No public source identified, no search beyond the samples.
- pmd, psm, skmod: no public source known, no search beyond the samples. granny.dll: commercial RAD library, no released source.

## Leads

- AMD Athlon SDK 3.1 and its 3DNow! library: archived copies of
  `http://www.amd.com:80/devconn/3dsdk/downloads/library.zip` (20000817095743) and `amdsdk3.1.zip` (20000817095717). **Not downloaded:**
  downloading counts as accepting a licence that treats the source as confidential and forbids passing it on in source form.
  The user must decide. Even if accepted, its text could not go into this repository.
- `memcpy_amd.zip` (AMD): archive has only 404 answers. Official libvorbis-1.0rc3 archive: no longer on the Xiph server; the repository state replaces it.

## Downloads

| Directory | URL | SHA-256 | Licence |
|---|---|---|---|
| libogg-1.0rc3 | `https://ftp.osuosl.org/pub/xiph/releases/ogg/libogg-1.0rc3.tar.gz` | `e907b7bc56de5a9dd0c5f062c7b0340a6295671cf2c6ad994d5f62919c9e1b0b` | BSD style |
| libvorbis-1.0rc2, -1.0 | `https://ftp.osuosl.org/pub/xiph/releases/vorbis/` | in `PIN` | BSD style |
| vorbis-git-*, ogg-git-* | `https://codeload.github.com/xiph/{vorbis,ogg}/tar.gz/<revision>` | in `PIN` | BSD style |
| zlib-1.1.3, -1.1.4, -1.0.4 | `https://zlib.net/fossils/` | in `PIN`; 1.0.4 `e5c260cd3db1370fb3e0c193e9cbd9f127a9bd055d622b3fb55b82747f6e5b24` | zlib |
| ijg-jpegsrc.v6b, .v6a | `https://www.ijg.org/files/` | in `PIN` | IJG |
| intel-ap928 | `http://web.archive.org/web/20140520144910id_/http://download.intel.com/design/PentiumIII/sml/24504301.pdf` | `44a8815ffbb18a4f7f5d0b9db182967e5b29126ab910ce388282b29bcf44c56c` | Intel copyright, no licence granted |
| dx81sdk-dxerr8 | `http://web.archive.org/web/20040102144001id_/http://download.microsoft.com/download/whistler/dx/8.1/W982KMeXP/EN-US/DX81SDK_FULL.exe` | `DxErr8.lib` in `PIN`; `dxerr8.h` `0ee319977c963f8b8eec972f15756c86913e01f7ffdc37ab70cc98711c0afb7a` | Microsoft SDK EULA (text beside it) |

The Xiph archives match the published SHA256SUMS. From the DirectX 8.1 SDK (173778784 bytes; Microsoft's own link now answers 404) only the
library, its header and the licence texts were read by HTTP range from the ZIP; its CRC was checked, the whole package was not hashed.
