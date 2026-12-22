# Matching: commands, states, proof rules

    python -I tools/pelib.py                              # oracle hashes
    python -I tools/odis.py MODULE RVA|NAME [SIZE]        # annotated disassembly
    python -I tools/match.py MODULE FILE.cpp [-f SUB] [-v] [-GX]   # one unit, strict comparison, side-by-side diff
    python -I tools/second.py FILE.cpp [-f SUB] [-v]      # same source against the unoptimized p3builder.exe
    python -I tools/negctl.py                             # deliberate errors that must be rejected
    python -I tools/verify.py [--report|--accept]         # gate: oracles, controls, all units, regressions against config/accepted.json
    python -I tools/readme.py                             # update the README progress table from config/accepted.json
    python -I tools/publish.py                            # integrator: gate a clean export of HEAD, push main only if it passes

| State | Meaning |
|---|---|
| STRICT | every byte of the census extent equal, padding only filler, every relocation (code, owned EH tables, literals, vtables, records) bound to a proven target |
| RELOC_NORMALIZED | bytes equal with relocations masked; at least one target unproven (listed) |
| MISMATCH / UNPLACED | differs / no evidence which original function this is |
| LIBRARY_IDENTIFIED | whole section of a known library with all fixups checked (`db/library.json`); never counted as reconstructed |

How a target gets proven: export or import name; library binding; CodeView/COFF name (pmd); `config/symbols*.json` with its evidence; contents (private literals, tables and
records are compared recursively); two independent users that agree; or a compiler-named initialiser located by the unique globals it references. A clash anywhere turns all users into MISMATCH.
Extents come from `tools/census.py`, which never sees a candidate.

Files: units in `config/units*.json`, names in `config/symbols*.json` (one suffix per writer so that parallel lanes never share a file), accepted set in `config/accepted.json`
(only `verify.py --accept` writes it, only the integrator runs it).
