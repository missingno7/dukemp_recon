# Matching: commands, states, proof rules

    python -I tools/pelib.py                              # oracle hashes
    python -I tools/odis.py MODULE RVA|NAME [SIZE]        # annotated disassembly
    python -I tools/match.py MODULE FILE.cpp [-f SUB] [-v] [-GX]   # one unit, strict comparison, side-by-side diff
    python -I tools/second.py FILE.cpp [-f SUB] [-v]      # same source against the unoptimized p3builder.exe
    python -I tools/negctl.py                             # deliberate errors that must be rejected
    python -I tools/verify.py [--report|--accept]         # gate: oracles, controls, all units, regressions against config/accepted.json
    python -I tools/readme.py                             # update the README progress table from config/accepted.json
    python -I tools/publish.py [--accept]                 # integrator: accept from a clean export of HEAD, gate it, push main only if it passes
    python -I tools/attacks.py [NAME] [-v]                # wrong sources that the comparator must repel or flag

| State | Meaning |
|---|---|
| STRICT | every byte of the census extent equal, padding only filler, every relocation (code, owned EH tables, literals, vtables, records) bound to a proven target |
| RELOC_NORMALIZED | bytes equal with relocations masked; at least one target unproven (listed) |
| MISMATCH / UNPLACED | differs / no evidence which original function this is |
| LIBRARY_IDENTIFIED | whole section of a known library with all fixups checked (`db/library.json`); never counted as reconstructed |

How a target gets proven: export or import name; library binding; CodeView/COFF name (pmd); `config/symbols*.json` with its evidence; contents (private literals, tables and
records are compared recursively); two independent users that agree; or a compiler-named initialiser located by the unique globals it references. A clash anywhere turns all users into MISMATCH.
Extents come from `tools/census.py`, which never sees a candidate. Closing is a greatest fixed point: a callee proves its caller only if it is STRICT itself, and targets seen only
inside data (vtable slots, record members) need the same proof as targets in code.

- Data: contents are compared completely, zero-initialised objects must be zero in the original, a table must reach the next object, and an initialised original object that no unit
  defines stays unproven. A name plus offset must stay inside the named object. In prism3d.exe (no `.reloc`) a literal address in code is rejected.
- Hand-written bindings must cite an address from which the original refers to the target (`vtable slot 3 of 0x3040`, `called at 0x1234`).
- Sources are scanned: no `_emit`, `naked` or byte data, and no `__asm` outside the functions listed in `config/assembly.json`. For those the gate checks that the original has the same
  instructions at every cited address, that only operand moves surround them, and that the compiler never produces them from any of our C++ units.
  A unit may be listed once; an original object may be claimed by one source object only.
- The compiler must not make the same instructions elsewhere. Where assembly stands in the compiled code is asked of the compiler: a second build has a marker (`test eax, NUMBER`)
  around every approved block, and without the markers it must be the same instructions as the real build. An occurrence is excused only inside such a block; if the builds differ,
  nothing is excused. Occurrences are compared as whole instructions in any stack slot, never as bytes: `xorps` (0f57c0) also lies inside `xorpd` (660f57c0). An entry that fails excuses
  nothing, two entries cannot cite the same original bytes, and each needs a matching function with its own block at a cited address.
- What bytes cannot decide is flagged, not hidden: `self` (a variable or helper known only under our name, proven by consistent use or bound by hand with the evidence cited), `folded` (the linker merged identical functions under several names).
- `tools/attacks.py` (46 attacks, part of the gate) and `tools/negctl.py` must be repelled on every run. They come from an independent review that broke the first version of the comparator in 24 ways.

Files: units in `config/units*.json`, names in `config/symbols*.json` (one suffix per writer so that parallel lanes never share a file), accepted set in `config/accepted.json`
(only `verify.py --accept` writes it, only the integrator runs it).
- Better names for accepted functions: list `at`, `old`, `new` and `why` in `config/renames.json`. The gate allows it only for names we invented, and only while the function is STRICT at the same address and size.
