# Plan for the full campaign

Remaining after the pilot: about 4,140 functions with 1.18 MB of code, plus about 2,900 compiler fragments (39 KB) that follow from them. 48 % of the remaining code lies in functions of 300-1,200 bytes.

## Order

1. **Types first (2-3 lanes).** Correct layouts and member types of the classes with the most unfinished code: `class_12b838` (base of all monsters), `class_12bbc0`, `actor_player_e`, `game_module_t`,
   `actor_model_e`, particle and sound helpers. In the test, wrong member types cost more attempts than anything else. Give members real names here, when their use is clear.
2. **Float order (1 lane).** The rules for inlining and stack slots are found. What decides the order of float operations is not, on the near misses `0x35120`, `0xb8700`, `0x8cca0`, `lerp_vertices`, `pmd_alloc`. About 1,000 unmatched functions contain several float operations.
3. **Game code by class family (6-8 lanes).** One lane owns a family completely, header included: monsters, player, weapons and projectiles, effects and particles, movers and triggers, camera and tracks, user interface, bosses.
   Order inside a family: base class, then the classes that share most code.
4. **Engine (2-3 lanes).** prism3d (memory, processes, spawn, renderer front end, console), then the rest of p3shared, with `p3builder.exe` and the 18 Wheels of Steel build as witnesses. Drivers and loaders alongside.
5. **Whole modules.** Get the DirectX 8.1 libraries first (dx8, input and ds8 need them). As soon as all functions of a module are there: link it, compare the file, settle file structure and unused data. Small modules first.
6. **Names and reading.** Replace placeholders with names whose evidence is written down. Independent review of a sample of every lane's source.

## Rules that proved themselves

- A file has one owner at a time. Header changes to a shared class go through its owner.
- One honest draft of every function in the assignment first, then rounds of improvement. A limit of about 15 compiles (25 above 600 bytes), then on to the next. Near misses are kept.
- Lanes verify against all units together. The supervisor runs the gate on a clean export, commits and pushes.
- Generated class files are ordinary source now. `tools/classgen.py --dump` can still give a first draft of a method.
- Keep a random sample per stage and report its rate, so that the forecast stays honest.

## Effort (basis: the large-function sample)

16 functions, 13.5 KB, took one lane 36 minutes and 184 compiles: 2.7 minutes per KB attempted, 77 % matched. The remaining 1.18 MB would be about 53 lane-hours for a first pass, or 7-9 hours with 6-8 lanes.
After that pass, 80-85 % of all bytes should match. The rest is the expensive part: hard vector code, very large functions, and names. No reliable figure exists for it.
The sample covers one kind of code and includes warm-up on headers, so the estimate can be off by a factor of two.
