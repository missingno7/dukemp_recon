# Debug information and relative builds: what was searched (2026-12-22)

States: `searched-not-found` (scope), `located-inaccessible`, `obtained-not-analysed`, `analysed-absent`,
`confirmed-present`, `not-investigated`. "Debug" = COFF symbols, CodeView/FPO/MISC directory, PDB/MAP/DBG/LIB/OBJ.

Reproduce: `python -I build/workers/RELATIVES/get.py` (URLs in `sources.tsv`, files to `research/relatives/`), then
`python -I tools/debugscan.py research/relatives --json rel.jsonl` and `... <jsonl/paths> --db db/relatives.json`.
Control: on `assets/duke` (CD, 17 PE) the scanner flags `sys/pmd.dll` and nothing else; on `assets/gog`, only `sys/pmd.dll`.
Flags on Microsoft/NSIS redistributables inside installers are noise (their own `.pdb` names).

## Duke Nukem: Manhattan Project material

| Item | State | Detail |
|---|---|---|
| CD 1.0.0 `sys/pmd.dll` | confirmed-present | COFF 908 symbols + NB11 (218 KB). Build 2002-05-02, sha `f2542d54` |
| 1.01 patch / GOG `pmd.dll` | confirmed-present | Same kind, 2002-06-11, sha `9ced3a9d` |
| 1.01 demo `pmd.dll` | confirmed-present | Same kind, 2002-06-28, sha `f6e3fcef` |
| All other PE of CD, GOG, patch, demo, editor 1.01 | analysed-absent | No symbols, CodeView or PDB path |
| `dnmp_101.exe`, `dnmp_demo_101.exe` installer remainders | obtained-not-analysed | 4 embedded cab/zip ranges 7-Zip rejects (rc=2) |
| Editor `p3builder.exe` | analysed-absent (debug) | 598 exports, 501 mangled: 22 names `p3shared.dll` lacks (`cbuf_t`) |
| Demo 1.00 / press or preview build | searched-not-found | archive.org, discmaster (only `dnmp_demo_101.exe`), web search |
| Sample maps 011303 | not-investigated | On discmaster (3D Realms FTP copies); map data only. dukenukemmp.com URL is dead |
| Xbox 360 prototypes (Jan/Apr 2010) | analysed-absent (files) | No PDB/MAP; `default.xex` encrypted, not analysed (lane XBOX). Hidden Palace pages say nothing on symbols or porter |
| iOS 1.0.11 executable (may keep C++ symbols) | located-inaccessible | App Store purchase. See `docs/external.md`. Would give original internal names |
| Mac App Store / Steam macOS depot 240202 | located-inaccessible | Purchase. Native or Wine wrapper: unknown (sources disagree) |
| Steam depot 240201 file list | located-inaccessible | steamdb.info returns 403. Would show whether Steam ships another build |
| PDB/MAP leak, SDK, source fragments, developer postings | searched-not-found | Web search EN/CZ/RU/DE/PL, GitHub code and repo search |
| 2010 porting company | searched-not-found | Press conflicts (3D Realms / Sunstorm / Spawn Studios); no engine statement |
| Symbol servers | not-investigated | None known for these publishers |

## Relatives (all from magazine cover discs via discmaster, archive.org, or sunstorm.net via Wayback)

| Product, build date | State | Debug | Engine layout, linker |
|---|---|---|---|
| Hard Truck: 18 WoS patch 1.2, 2002-11 | **confirmed-present** | `sys/pmd.dll` NB11, 221 KB, ~24 % of its bytes literal in the patch | Duke's 14-module layout, VC6 |
| Hunting Unlimited 2 demo, 2003-09 | analysed-absent | none | gfx/snd/inpshared split, VC6 |
| 18 WoS Across America demo, 2004-01 | analysed-absent | none; `prism3d.exe` packed (7 functions found) | split, VC6 |
| 18 WoS Pedal to the Metal demos, 2004-08 and 2004-11 | analysed-absent | only `istart.exe` PDB path | split, VC7.1 |
| Hunting Unlimited 3 demo 2005-01, OceanDive 2005-03, Convoy 2005-08, Deer Drive 2006-04, Haulin 2006-09 | analysed-absent | PDB *paths* only (`d:\devel\prism\obj\...\game.pdb`) | adds `p3core.dll`, VC7.1 |
| PTTM patch 1.07 | obtained-not-analysed | Inno payload not unpacked | |
| Deer Hunter 5 patch 1.1 (Sunstorm, 2001) | analysed-absent | none; other engine (`STE3*.dll`, MFC), not Prism3D | VC6 |
| Deer Hunter 5 demo | obtained-not-analysed | InstallShield cabs not unpacked; same product, low value |
| Hard Truck: 18 WoS disc and GOG copy | **confirmed-present** | Supplied by the user. Complete debug data in `pmd.dll`; adds no layouts for Duke, see `docs/external.md` | July and November 2002 builds |
| Hard Truck 18 WoS Steam depot 1318751 | located-inaccessible | Purchase |
| Hunting Unlimited 1, Shark!, 911 Fire Rescue (2001, `sys/` layout, earliest relatives) | located-inaccessible | Only retail copies in pirate compilations seen; `pmd.dll` 32-37 KB suggests stripped |
| Free demos of HT 2002, HU1, Shark, 911, Deer Drive 2001 | searched-not-found | archive.org, discmaster filename search; Wayback was largely offline for scssoft.com |

## Comparison results (GOG target)

- No relative module is byte-identical or `.text`-identical to any Duke module (ogg/vorbis are a third-party matter).
- HT 1.2 sizes: `client`, `ds8`, `gl`, `input`, `psm` equal the **CD** sizes (28672, 69632, 69632, 36864, 57344);
  hashes differ. GOG `gl` is 61440, so the `gl` equality holds for the CD only. `dx8` and `loaders` differ.
- `tools/correspond.py`, exact+masked functions (functions / Duke bytes):
  HT 1.2 `p3shared` 872 / 68 KB of 195 KB, `prism3d` 744 / 66 KB of 197 KB (lower bound: unpatched bytes are holes);
  HU2 `p3shared` 560 / 48 KB, `prism3d` 588 / 52 KB.
- Name transfer to unnamed Duke functions is small: 5 one-to-one exact/masked and 14 structural candidates
  (`build/workers/RELATIVES/transfer.py` -> `name_candidates.json`).
- `db/relatives.json`: 28.5k rows; 4656 distinct mangled names outside Duke builds (vocabulary for classes and methods,
  not proof that Duke has the same signature). Hard Truck adds `cd_builder_t`, `r_packet_t`, `helper_e` and others.

## Most valuable open leads

1. (Closed) Hard Truck: 18 WoS (2002): obtained, see `docs/external.md`. Earlier plan: A legitimately owned Hard Truck: 18 WoS (2002) `sys/` directory (disc or Steam): full `pmd.dll` symbols if
   unstripped, and 1.0 base files to rebuild patch 1.2 completely (`prism3d`, `p3shared`, `game.dll`).
2. (Closed) The iOS executable: 1.0.14 names no game functions, see `docs/external.md`.
3. SCS demos from 2001-2002 on cover discs under other file names (InstallShield payloads that discmaster did not unpack).

## Downloads (`research/relatives/`)

`dm:` = https://discmaster.textfiles.com/file/ , `ia:` = https://archive.org/download/ , `wb:` = https://web.archive.org/web/

| File | Bytes | SHA-256 | Source |
|---|---|---|---|
| Games - Eighteen Wheels Of Steel.exe | 151330659 | `83ec0b138c77578e6ae022e6afebf849830cfcddb8ff2aaf6deb3b708e558f53` | `dm:42385/PC_Gamer_DVD_Issue_135_Side_A_May_2004_PCG135DB0504.iso/Content/Games%20-%20Eighteen%20Wheels%20Of%20Steel.exe` |
| pedaltothemetalsetup.exe | 93773427 | `7106d067175f8e30e1eaafd6945ef06cdd520aa85d464fa365c31c39a1362bb0` | `dm:36323/Game.EXE_10_2004_DVD.iso/Demos/Simulation/18%20Wheels%20of%20Steel%20-%20Pedal%20to%20the%20Metal/pedaltothemetalsetup.exe` |
| PTTM_Patch_1_07.exe | 1765449 | `bbe26a0780f2f9e8f75d7cbd2e62ae37fabb16e8f554b0de60f288cb72329d27` | `dm:36330/Game.EXE_05_2005_DVD.iso/Patches/18%20Wheels%20of%20Steel%20-%20Pedal%20to%20the%20Metal%20v1.07/PTTM_Patch_1_07.exe` |
| 18wheelsofsteelconvoy.exe | 134640404 | `5ee94abda047460dc6f04906dcba8dadc5c24ef1f7a901facbc74eddbe9a8c91` | `dm:36336/Game.EXE_11_2005_DVD.iso/Demos/Racing/18%20Wheels%20of%20Steel%20-%20Convoy/18wheelsofsteelconvoy.exe` |
| huntingunlimited3setup.exe | 323444736 | `ae3b7a8a0da4f98651a4d7d482f8f8bc503625fd208e9f78db55460abf56b879` | `dm:36338/Game.EXE_01_2006_DVD.iso/Demos/Action/Hunting%20Unlimited%203/huntingunlimited3setup.exe` |
| oceandive_setup.exe | 25175056 | `0e4799f33b6248d3c5fd0f5f60ad3c1555f532923e97de423fe6bf99c850d963` | `dm:31767/EnterDVD_07_2005.iso/Gadzety/OceanDive%201.1/oceandive_setup.exe` |
| deerdrive.exe | 23989627 | `a32cd71ac2c657eb3ea17fd53050e5d139138acfbe0f7832508f2bbc3e2f5d03` | `dm:36491/Level_2006-05_139_DVDA_Divine-Divinity.iso/Demos/Deer%20Drive/deerdrive.exe` |
| 18wheelshaulin.exe | 150953462 | `7546183a0bafe7e1755ec5d47fa8dd7b66423a4b0b348fb4ec9adcb1e27d35ed` | `dm:39881/Kybermys_2007-02_cd.bin/18wheels/18wheelshaulin.exe` |
| p3shared.dll | 323584 | `f0e1710c9f257cbc1816636d0d22e435092157305b092971561cf60023413d44` | `dm:36312/Game.EXE_11_2003_DVD.iso/Demos/Simulation/Hunting%20Unlimited%202/data1.cab/App_Executables/p3shared.dll/p3shared.dll` |
| prism3d.exe | 385024 | `e62d0f38d37bbf927bab6e92b9e04377e3d4ac5e358161a3b791f31c59bfe438` | `dm:36312/Game.EXE_11_2003_DVD.iso/Demos/Simulation/Hunting%20Unlimited%202/data1.cab/App_Executables/prism3d.exe/prism3d.exe` |
| hu2demo.exe | 327680 | `c5b0c23eb5b59b79a9c721107c5e0298d89cff8b4cb66375b8bdae74983f2115` | `dm:36312/Game.EXE_11_2003_DVD.iso/Demos/Simulation/Hunting%20Unlimited%202/data1.cab/App_Executables/hu2demo.exe/hu2demo.exe` |
| loaders.dll | 32768 | `a113b51874cc2d91a1d8b47b359eb8abe3a17d520be26776fbcf9bf04b1e2be9` | `dm:36312/Game.EXE_11_2003_DVD.iso/Demos/Simulation/Hunting%20Unlimited%202/data1.cab/App_Executables/lib/loaders.dll/loaders.dll` |
| psm.dll | 65536 | `bc7b6a6fa3cff5fcd9e8cea5c5710baa0ba85218cb651cec982d0afd091c817d` | `dm:36312/Game.EXE_11_2003_DVD.iso/Demos/Simulation/Hunting%20Unlimited%202/data1.cab/App_Executables/lib/psm.dll/psm.dll` |
| gfxshared.dll | 184320 | `a6ca10366f4382478e9c71ad3e24e76ee1594fd2cd4dcd11295232fa80580540` | `dm:36312/Game.EXE_11_2003_DVD.iso/Demos/Simulation/Hunting%20Unlimited%202/data1.cab/App_Executables/gfxshared.dll/gfxshared.dll` |
| sndshared.dll | 24576 | `70b4028114824a5ed899ddd650e17499cd6b68b681b299a850be280d29e28a01` | `dm:36312/Game.EXE_11_2003_DVD.iso/Demos/Simulation/Hunting%20Unlimited%202/data1.cab/App_Executables/sndshared.dll/sndshared.dll` |
| inpshared.dll | 20480 | `4b5e25e99041945f9c4ca0b873a67d23046e3aff5b0d9b60cea6eba2a3aebcf4` | `dm:36312/Game.EXE_11_2003_DVD.iso/Demos/Simulation/Hunting%20Unlimited%202/data1.cab/App_Executables/inpshared.dll/inpshared.dll` |
| dh5v10-v11.exe | 2406918 | `7a7474b9ae247adc4401fecfa73dab918cc51d189289982e518e37d692892f18` | `wb:20011204205116id_/http://www.sunstorm.net:80/files/dh5v10-v11.exe` |
| DeerHunter5Demo.exe | 84384529 | `ad54ec7ac5aadeeb2318cd6e06afcc9b544d5b5070684c8627d6fefdf0ce7971` | `wb:20071017162154id_/http://www.sunstorm.net/files/DeerHunter5Demo.exe` |
| ht18wos_patch_1_2.exe | 2949555 | `914180a9de43c51e0cb96a9760677d5dd6f2d9ae6c4a747e9e51903e9dbbb3d8` | `ia:ht18wos_patch_1_2/ht18wos_patch_1_2.exe` |
| PedalToTheMetalSetup.exe | 96760276 | `68abd586248d60e07934bb62d1c26bf8fe813174c4ecc3e9aa45218b3be4d14b` | `ia:PedalToTheMetalSetup/PedalToTheMetalSetup.exe` |
