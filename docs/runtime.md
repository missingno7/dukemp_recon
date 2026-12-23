# Smoke test of the built game

Done on 2026-12-23 with `tools/runtest.py` (Windows 11, GeForce RTX 4090). It looks for concrete errors of the reconstruction. It proves nothing about matching and counts nowhere.
A strict function cannot differ in a run; what can is the open functions (`near/`), the data and the linking.

## Method

`setup` makes two disposable copies of the GOG installation in `build/run/`: `orig` as it is, `ours` with the files of `tools/build.py` laid over it. `assets/gog` is only read; `guard` compares the hash of every file with
those taken before the first run (unchanged). The launcher is never started, as it alone uses the registry. The game writes its log, configuration, states and pictures below its own folder.
`run WHICH SCENARIO` starts the program in a window, lists the loaded modules with their hash, plays with real key presses and takes the pictures with the command of the game.

## Result

| Scenario | Modules in `ours` | Result |
|---|---|---|
| start and quit | all built, but `duke_base` and `granny` original | first picture identical to the last pixel, log identical but for CPU speed and free memory |
| menu, level (walk, jump, shoot, quick save, restore, menu), OpenGL | the same | same behaviour, sound present, exit code 0 |
| level; one level of each of the 8 episodes | all built, only `granny` original | same scenes as the original, exit code 0, no crash file, no new error in the log |

No error of the reconstruction was found. Differences between two runs of the game (smoke, poses, choice of a message) come from time and the random seed and also occur between runs of the original.

- Not tested: named saves, full screen, joystick, boss fights, end of an episode, all other levels.
- `psm.dll` is loaded by neither version in these scenarios, so its function 0x4d10, open then and exact since, was not run.
- The first start from a new path lists 224 more display modes in the log, also with the original. It is Windows, not the game.
- Our `duke_base.dll` is the unedited 1.0.1 and wants a CD drive with the label `DNMP` and the installer file. A plain ISO made from the disc image in `assets/cd` and mounted in Windows satisfies it. Without the disc the game asks for it.
- The edit of GOG (`jne` to `je` at 0xe0f2f) turns the check around: with the disc present, the DLL of GOG asks for the CD and does not start.
