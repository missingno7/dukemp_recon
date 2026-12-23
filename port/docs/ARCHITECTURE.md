# The port: design

`src/` is the reconstruction and stays strict: the port compiles it as it is and never writes to it. Everything the port needs is in `port/`.
Only what talks to the system is new, written directly on SDL3 as devices of the engine's own interfaces. Windows, DirectSound, DirectInput and Direct3D
are not imitated.

    src/  ──(tools/overlay.py: changed copies in the build folder)──►  8 modules ─┐
    port/platform/render.cpp, sound.cpp, input.cpp ──────────────────► 3 devices ─┤ objcopy: names private to each module
    port/granny/granny.cpp (STAND-IN) ────────────────────────────────────────────┼─► one program (dukemp.exe, libmain.so)
    port/platform/sdl_*.cpp (the only files that see SDL) ────────────────────────┘

| Folder | Contents |
|---|---|
| `platform/` | `port.h`: the border between engine and system. `sdl_*.cpp`: files, clock, window, events, sound, gamepads. `render.cpp`, `sound.cpp`, `input.cpp`: the devices |
| `engine/` | replacements of whole units: modules, window and events, CPUID; `check.cpp`: hooks for the tests |
| `functions/` | single functions put in the place of one in `src/` (assembler, calls of Windows) |
| `include/` | the tiny `windows.h`, names of Microsoft's C library, `prelude.h` (in front of every unit) |
| `granny/` | stand-in for granny.dll |
| `tools/`, `tests/`, `docs/` | see BUILD.md |

## One program out of modules that load each other

The original has 11 DLLs beside the program. They define the same names (each has `DLL_register`, `error`, its own tables of `vexgen/`), so they cannot simply be linked together.
`tools/modules.py` links each module on its own into one object, adds `.MODULE` to its names with `objcopy`, and writes the table of the exported names.
`sys_library("sys/gl")` then finds the module in that table, runs its static constructors once, and `GetProcAddress` looks up names in it. The engine sees what it always saw.
Exports, imports and the order of the units come from `config/link.json`.

## How a part of src/ is replaced

1. **A whole unit**: a line in `port/replaced.txt`.
2. **One function**: a file in `port/functions/` with the unit and the first line of the function. The rest of the unit stays in use.
3. **A line that 64 bits read differently**: an entry in `port/overlay.json` with its reason. `port/offsets.json` (made by `tools/offsets.py`: offsets as numbers in the
   tables of values → `offsetof`) is empty while `src/` has no such numbers. See the last section.

The copies exist only in the build folder; the compiler sees them at the path of the original (`-ivfsoverlay`). Never an `#ifdef` in `src/`.

| Not compiled | In its place |
|---|---|
| `src/gl/*` | `platform/render.cpp` |
| `src/dx8/*` | nothing; one renderer is enough |
| `src/ds8/*` | `platform/sound.cpp` + `sdl_sound.cpp` |
| `src/input/*` | `platform/input.cpp` + `sdl_gamepad.cpp` |
| `src/prism3d/wndproc.cpp` | `engine/window.cpp` + `sdl_window.cpp` |
| `src/prism3d/msjexhnd.cpp`, `net_udp.cpp` | nothing (crash log of Windows; sockets nothing registers) |
| `src/p3shared/cpuid.cpp` | `engine/cpuid.cpp` |
| `src/p3shared/simd/*.asm` (7) | nothing; the C++ versions of the engine itself, which its option `-nocpu` selects |

| Function replaced (`port/functions/`) | Reason |
|---|---|
| `rgb.cpp`: `rgb_add`, `rgb_sub`, `rgb_scale`; `vmath.cpp`: `sincos`; `vstring.cpp`: `v_mepcpy4_1` | inline assembler |
| `cpu_init.cpp`: `p3d_init_cpu_trampoline` | would choose the assembler files |
| `sys.cpp`: `sys_init`, `sys_library`, `tmr_*` | modules, clock (also inline assembler) |
| `mem_sys.cpp`: `mem_info`, `mem_sys_size`; `vfs_os.cpp`: `os_scan`; `rend_if.cpp`: `rend_update_window`; `winmain.cpp`: `WinMain` | Windows |
| `map_resources.cpp`: `texture_table_load` | reads a file straight into a structure with 4-byte pointers |
| `accel.cpp`: `flush` | exported `inline` function that other units call |

## The tiny windows.h

`port/include/windows.h` has only the types and functions that units use beside their own logic. Do not add to it to make a device driver compile.

| Units | What they use |
|---|---|
| all `vexgen/*.cpp`, `*_dll.cpp`, `client.cpp`, `p3shared.cpp`, `game_dll.cpp` | `HINSTANCE`, `GetProcAddress` |
| `prism3d/core.cpp`, `mem_sys.cpp` | `VirtualAlloc`, `VirtualFree` |
| `prism3d/vfs_zip.cpp` | `CRITICAL_SECTION`: one lock per archive |
| `prism3d/input.cpp` | pointer: `GetCursorPos`, `ShowCursor`, `SetCapture` ... |
| `prism3d/process.cpp`, `rend_if.cpp`, `winmain.cpp` | `PeekMessage` (hands over the events of SDL), size of the screen |
| `prism3d/sys.cpp`, `hw.cpp` | types of structures only; `hw.cpp` includes `winsock.h`, which is empty |
| `duke_base/game_module.cpp` | drives, for the CD; there are none |
| `duke_base/bitmap_file.cpp`, `p3shared/jpeg.cpp` | head of a .bmp file; one type |
| `actor_model_e`, `ego_e`, `mover_adv_e`, `mover_sub_e` in `duke_base/classes`; `prism3d/vfs.cpp`, `vfs_os.cpp`, `p3shared/file.cpp` | `min`/`max`, names of the C library |

## Renderer: new module on the same interface

`src/gl` was not kept. It is fixed function throughout (`glMatrixMode`, `glTexEnv`, `glTexGen`, `glAlphaFunc`, `glFog`, client arrays, `glLockArraysEXT`), and none of that exists in OpenGL ES 3;
it would need a translation layer such as gl4es. The state the engine asks for is small: texture environments replace, modulate and add, alpha test, fog, sphere map, texture matrix.
`render.cpp` makes one short shader per combination and is the same for GL 3.3 and ES 3.0. `src/gl` stays the description of what each state means.
The engine draws into a buffer of the size of its display mode; at the end that is brought to the window with gamma and black borders, so any screen works.
Known differences: textures always have 8 bits per channel (`gl_tex_quality` has no effect); mip levels come from the driver; a LOD bias of 1.0 counts as none.

## Sound

`sound.cpp` keeps the rules of `src/ds8` (when a sound starts, loops, is muted by distance; volume curve within 0.05 dB). `sdl_sound.cpp` mixes on SDL's audio thread.
Differences: a stream is read into memory at once, so no second thread uses the file system of the engine; `.wav` is not supported (all 700 sounds are `.ogg`);
the balance of a sound to the side is **a rule of our own**, because that of DirectSound is not known here.
The sounds use *floor 0* of Vorbis, which stb_vorbis cannot decode. Xiph's libogg and libvorbis are used, as in the original.

## Input

Keyboard and pointer come as events of the window, by the way the engine has for a computer without DirectInput. Module `input` has the gamepads, numbered as an Xbox gamepad under
DirectInput; the game binds them itself (`input.cfg`: `js_up`, `js_b1` ...). Only gamepads that are there at the start are seen, as in the original.
In dialogs of the game only up and down of a gamepad move the choice (`duke_base/game_callbacks.cpp`); that is so in the original.

## Files, saves, threads

- `port_path` knows two folders: the current one, where the port writes, and `DUKEMP_DATA`, which it only reads. A file to be changed is copied first. Saves, configuration and log go to the first.
- Where upper and lower case matter, names are looked up without regard to case.
- The engine runs on one thread. SDL has one more for sound, which touches only the mixer.
- The engine puts large buffers on the stack (`_alloca`). On Android it must run on a thread with a stack of several MB: **not done yet**.

## Stand-ins

- `port/granny/granny.cpp`: all 52 functions skmod imports. **Every model is empty**: one still bone and a triangle without a surface; animations last a second and move nothing. Duke and all
  other skinned figures are invisible. It says so once on stderr. It goes when `src/granny` can be linked.
- Drives and CD in `windows.h`: there are none, so the check finds no disc (next section).

## The edits of GOG

`src/` is the code before two edits that GOG made to the finished `duke_base.dll` (`config/oracles.json`, `post_link_edits`). The port makes the same two in its copies (`port/overlay.json`, the entry
with that reason), as the owner of the project decided on 2026-12-23: the CD check is turned round (0xe0f2f), so the game starts without a disc, and one call at the start of the fight with the pig's
helicopter is gone (0x969b). Nothing else is changed about the check.

Open: the main menu stands on black. In the original a bomb falls through glass and the level of the demo shows behind it (`ui_hdl_nuke_e`); both are Granny figures. Look again when `src/granny` is linked.
## What stays out of src/

The first survey found about 330 places that 64 bits read differently. On 2026-12-23 the 250 of them that also make the reconstruction better went into `src/`: real types of members instead of
`int` and `char[]`, `offsetof` and `sizeof` instead of numbers, `va_list`, the return types the host really has. No byte of the machine code changed.

`port/overlay.json` keeps the rest, because it says nothing about the original: `ptrdiff_t` and `size_t` for distances and addresses, the variable of a `for` used behind the loop (valid in Visual C++ 6),
casts that newer compilers ask for, packing of the mesh tables. `tools/check_changes.py` compiles all units with Visual C++ 6 both ways and shows that these keep the machine code too,
except the 5 entries marked `port_only`, which pass a `dstring_t` through `...`.
