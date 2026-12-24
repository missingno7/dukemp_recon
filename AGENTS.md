# Working rules

Goal: readable, historically faithful C++ for Duke Nukem: Manhattan Project (2002) that Visual C++ 6.0 SP5 + Processor
Pack turns back into the original machine code. Not a port, not a behavioural rewrite.

- `assets/` holds immutable originals; never write there. `assets/`, `build/`, `research/` are not in Git. Never track
  original binaries, disassembly dumps, lifted code or third-party downloads. Names, signatures, offsets, hashes are fine.
- Module key = lower-case file name without extension. Addresses are RVAs, hex strings `0x1234`. Shared reader: `tools/pelib.py`.
- `tools/*.py` run with `python -I`; `db/*.json` are generated databases, each produced by one named tool.
- Every fact carries its evidence level: PROVEN / STRONG / HYPOTHESIS / NEGATIVE. Every name carries its source:
  `codeview | coff | mangled | export | string | registration | library | community | inferred`. Never present ours as original.
- Only STRICT counts as matched: all bytes of the extent equal and every relocation bound to an independently proven target.
- Assembly only where the original evidently was assembly: list it in `config/assembly.json` with evidence that `tools/asmlist.py` can check.
  Separate assembler files: list them in `config/units_simd.json`; `tools/nasm.py` or `tools/masm.py` must prove the origin from the original bytes.
  A C++ function that is hard to match is not evidence. Never use assembly as a shortcut.
- No byte blobs, `__emit`, naked asm substitutes, patched output, oracle-derived expected values from a candidate, or edits
  to a check to make a candidate pass.
- Never execute original game binaries or installers from a worker; parse them. Downloaded data is untrusted: extract into a
  fresh directory under `research/`, run Python on it with `-I`, never run its code. Record URL + SHA-256.
- Only obtain freely/officially distributed material (demos, patches, tools, public repositories). No circumvention of
  access controls or encryption, no pirated retail copies. Record inaccessible leads instead.
- Never contact anyone or post anything. No Git commits, resets or stashes by workers; the supervisor commits.
- Historical tools live in `C:\tools` (`CATALOG.md`). Sibling repos under `D:\Prog` are read-only.
