# The port: design

`src/` is the reconstruction and stays strict: the port compiles it as it is and never writes to it. Everything the port needs is in `port/`.
Only what talks to the system is new, written directly on SDL3 as devices of the engine's own interfaces. Windows, DirectSound, DirectInput and Direct3D
are not imitated.

    src/, near/ ──(tools/overlay.py: changed copies in the build folder)──► 9 modules ─┐
    port/platform/render.cpp, sound.cpp, input.cpp ───────────────────────► 3 devices ─┼─► one program (dukemp.exe, libmain.so)
    port/platform/sdl_*.cpp (the only files that see SDL) ─────────────────────────────┘

`tools/modules.py` makes the names of each module and device private (objcopy).

| Folder | Contents |
|---|---|
| `platform/` | `port.h`: the border between engine and system. `sdl_*.cpp`: files, clock, window, events, sound, gamepads. `render.cpp`, `sound.cpp`, `input.cpp`: the devices |
| `engine/` | replacements of whole units: modules, window and events, CPUID; `check.cpp`: hooks for the tests |
| `functions/` | single functions put in the place of one in `src/` (assembler, calls of Windows) |
| `include/` | the tiny `windows.h`, names of Microsoft's C library, `prelude.h` (in front of every unit) |
| `granny/` | what `src/granny` still lacks, see "Granny" |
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
| `sys.cpp`: `sys_frame` | even frame times, see "Screen and time" |
| `input.cpp`: `inp_cursor_set` | the 2D layer on screens that are not 4:3 |
| `ui_hdl_options_graphics.cpp`: `update_mode`, `update_device`, `update_renderer`, `update_tex_quality`, `update_tex_filter` | the port's own entries of the graphics menu |
| `mem_sys.cpp`: `mem_info`, `mem_sys_size`; `vfs_os.cpp`: `os_scan`; `rend_if.cpp`: `rend_update_window`; `winmain.cpp`: `WinMain` | Windows |
| `map_resources.cpp`: `texture_table_load` | reads a file straight into a structure with 4-byte pointers |
| `accel.cpp`: `flush` | exported `inline` function that other units call |
| `granny.cpp`: lock counters, `multiply_divide`, `TextToInteger`, `choose_lead`, `measure_lead`, `fill_words` | inline assembler |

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
`render.cpp` makes one short shader per combination and is the same for GL 3.3, ES 3.0 and ES 2.0; which one the driver has is found out at the start, on every system (`PLATFORMS.md`, with what ES 2.0 lacks). `src/gl` stays the description of what each state means.
With OpenGL ES the engine draws into the window itself. With OpenGL 3.3, where a hidden or covered window need not hold a picture, and wherever `r_gamma` is not 1, it draws into a buffer of that size, which is brought to the window at the end.

**What it costs.** Measured on a small tablet of 2016 (Galaxy Tab A, Mali-T830 with one core, 1920x1200) in `e01p01_a02`: 41 ms for a frame before, 14 ms now, 13 of them the processor. All of the difference had been added by the port:

| | ms for a frame |
|---|---|
| Controls for fingers, worked out for each pixel in every frame. Now each has a small texture, made again only when it looks different (`make_control`) | 9 |
| The last copy raised every pixel to the power 1.0. Now a plain copy without gamma | 8 |
| `highp` for colors in the fragment shaders; now only for places in a texture and distances (`FINE`) | 2 to 5 |
| The buffer of the size of the window and its copy | about 5 |
| The program is a library on Android: its own calls and variables went through the table for other libraries (`CMAKE_CXX_VISIBILITY_PRESET hidden`) | 1 |
| State that OpenGL already had was sent for each draw (`apply_state`) | the driver's part of the processor time fell from 83% to 66% of the game's own |

With `r_scale` 50 a frame had taken 38 ms, so the scale seemed to do nothing: these costs did not depend on it. What is left is the game's own work, spread over many functions.
To measure: `DUKEMP_STEP` without the limit of `port_gl_swap`, else waiting for the screen rounds every time up to 17, 33 or 50 ms; `simpleperf` of the NDK with a debuggable app for the functions.

Known differences: textures always have 8 bits per channel (`gl_tex_quality` has no effect); mip levels come from the driver; a LOD bias of 1.0 counts as none.

## Screen and time

The game runs at the size and the refresh rate of the screen. Decision of the owner of the project, 2026-12-23. The original changes the mode of the screen; the port never does.

**Size.** The renderer lists one display mode, and it always has the size of the window (`rend_update_window`, `PE_RECT` in `engine/window.cpp`): the whole screen without a border, or with `gl_fullscreen 0`
a window whose size is kept in `r_mode`. When the window changes (drawn larger, device turned or unfolded), the next frame has new buffers; textures and level stay.
The window is not closed when another program comes to the front.

**Render scale.** `r_scale` (percent, 25 to 200, kept in the settings) is the size of the picture of the world only. With another value than 100 the world has a buffer of its own; before the first text or picture of
the 2D layer it is brought to full size, with its depth (`finish_world`), so menus, displays and text are always sharp. The entry "resolution" of the graphics menu sets it: 25, then 30 to 100 in steps of 10, on the PC
also 150 and 200. Its label is changed when it is looked up (`game_module_t::sub_e8070`), in English for all languages.

**Graphics menu.** Three more entries of the original would do nothing here and give their places to what the port has (agreed with the owner, 2026-12-26): DRIVER is WIDESCREEN VIEW (`r_widescreen`), RENDERER is VSYNC (`r_sync`),
TEXTURE QUALITY is FRAME LIMIT (`r_maxfps`). The script of the page is that of the game; the handler puts a slider like that for gamma in the first line when the page opens (`port/functions/ui_hdl_options_graphics.cpp`).
The world behind the menu follows this slider; the setting itself changes only with ACCEPT. TEXTURE FILTER has two more values (`r_tex_filter`): 3 NEAREST, 4 BILINEAR (as it comes, like the original), 5 TRILINEAR, 6 ANISOTROPIC: trilinear and 16 samples, or as many as the driver has.
They hold for textures with smaller copies (the world and the models); pictures of the 2D layer stay as they are. On Android VSYNC and FULLSCREEN are hidden: the app always covers the screen and the system never tears a picture.

**Shape.** As in the original (owner's decision, 2026-12-26): `g_cam_fov` is the angle of the longer side of the screen. A wide screen shows the width of 4:3 and less above and below: a quarter less at 16:9.
Versions 0.1 to 0.12 showed the whole 4:3 picture and more beside it. That changed the game: enemies wake when they are in view (`class_137378::draw`), the X-3000 kills all that are, and shots end at the sides of the view (`sub_e8540`).
The 2D layer keeps its -1 to 1 for the 4:3 part. A picture from the left to the right edge of it (black, bars of films, console) goes on to the edges of the window (`rend_sub_bitmap`). The original stretches the 2D layer over the whole screen; the port does not. The big sign behind the main menu follows the 2D layer (`port_menu_angle`).
`r_widescreen` (0 to 100, 0 as it comes) gives more on a wide screen: at 100 the whole height of 4:3 and more at the sides, between them a part of the way. `port_camera_angle` turns it into another angle for the three cameras,
as if `g_cam_fov` were changed, so what the player sees, shots, and monsters that wake in view always agree. With 100 that is the rule of versions 0.1 to 0.12.
To put the displays into the corners, the groups 301 to 310 of `ui/scripts/scr_hud.sc` would be moved by (`port_edges` x - 1) after the script is read; they are separate already, but the strip is one row in the middle.

**Time.** The engine has no fixed tick: everything uses the length of the frame, so nothing has to be interpolated. The clock has microseconds instead of whole milliseconds, which at 120 frames made steps of
8 and 9 ms. `port_frame_us` gives the frames even lengths while they keep step with the screen. What still depends on the rate: a jump is 2.5 % higher at 240 than at 30 to 120; it is so in the original.
`gl_sync` is on by default. `r_maxfps` (0: the rate of the screen) limits the frames; the limit also holds when a driver does not wait or nobody sees the window. With `gl_sync` a limit that divides the rate of the screen (60 of 120)
waits for every second picture or so; another one lets the clock hold back, and a frame is still shown whole.
On Android `GameActivity` asks for the highest rate at the present size, because SDL does not, and passes on the rate that the system then gives.

## Sound

`sound.cpp` keeps the rules of `src/ds8` (when a sound starts, loops, is muted by distance; volume curve within 0.05 dB). `sdl_sound.cpp` mixes on SDL's audio thread.
Differences: a stream is read into memory at once, so no second thread uses the file system of the engine; `.wav` is not supported (all 700 sounds are `.ogg`);
the balance of a sound to the side is **a rule of our own**, because that of DirectSound is not known here.
The sounds use *floor 0* of Vorbis, which stb_vorbis cannot decode. Xiph's libogg and libvorbis are used, as in the original.

## Input

Keyboard and pointer come as events of the window, by the way the engine has for a computer without DirectInput. Module `input` has the gamepads, numbered as an Xbox gamepad under
DirectInput; the game binds them itself (`input.cfg`: `js_up`, `js_b1` ...). One that comes or goes later is taken over too, other than in the original.
In dialogs of the game only up and down of a gamepad move the choice (`duke_base/game_callbacks.cpp`); that is so in the original.

## Files, saves, threads

- `port_path` knows two folders: the current one, where the port writes, and `DUKEMP_DATA`, which it only reads. A file to be changed is copied first. Saves, configuration and log go to the first.
- Where upper and lower case matter, names are looked up without regard to case.
- The engine runs on one thread. SDL has one more for sound, which touches only the mixer.
- The engine puts large buffers on the stack (`_alloca`). On Android the activity starts it on a thread with 16 MB.

## Android

`port/android` is one activity on SDL's, without another library. `GameActivity` says where the data is (`DUKEMP_DATA`: `files/game` of the app's own external storage) and where the port writes
(`DUKEMP_HOME`: `files`), and starts the engine. `GameFiles` copies the folder that the user picks: first to `game.part`, so a copy that was stopped never counts as the game; no .dll and .exe.

| Event | What happens |
|---|---|
| Home, another app | SDL stops the thread of the engine. Before that the settings are saved, because Android may end the app there. `port_us` leaves the time out, so the game does not jump |
| Return | Goes on. The engine's own way for a lost focus (close the window, load all textures again) is not used, on the PC neither |
| GL context lost | `r_restart` of the engine: new window, textures again |
| Another app plays sound | Audio focus: the mixer goes on but gives silence, so the sounds keep their time |
| Back | Escape. Volume keys belong to the system |
| Rotation, unfolding | Landscape only, both ways round; a new size is taken over at once |

**Controls for fingers**: `docs/TOUCH.md` has the rules and what the source says about them. `include/touch_situation.h` is called once in a frame at the end of `game_base_proc_t::handler` (entry in `overlay.json`)
and only reads: state of the player, weapons, areas around him. It fills `port_situation`; `engine/touch.cpp` shows the controls for it and `render.cpp` draws them, as lines, with one shader over the finished picture.
In menus and dialogs a finger is the pointer. Each control drives the impulse with its name in `input.cfg`, so the keys the player binds do not matter. They are hidden while a gamepad is connected.
Size, strength, places and the rest of the settings are kept in `config.cfg`. Not there: a keyboard for text fields, a button for the impulse `zoom`.

**Where Android's C library differs** (`include/crt_posix.h`, `prelude.h`): `src/` has Microsoft's numbers for the flags of `open` (0x101), so `_O_*` keep them and are translated at the call. Android has a
`sincos` of its own, which the compiler calls for a pair of `sin` and `cos`; the engine's is renamed. SDL takes relative names from another folder than the C library, so `sdl_files.cpp` makes them absolute.
New memory is often zero on Android and hardly ever on Windows: that brought out a wrong class in `actor_player_e::sub_7d1e0` (corrected in `src/`), with which no trigger of a level worked.

## Granny

`granny.dll` is built from `src/granny` like the other modules; the order of its units and their addresses come from `config/units_granny.json`. It alone is compiled with C++ exceptions, as the original.
Functions that do not match yet are taken from `near/` by the build, listed in `port/drafts.json`; a draft gives way as soon as `src/` has the function, and `overlay.py` then says so. Nothing is copied into `port/`.

| File | Contents |
|---|---|
| `granny/bink_assembler.c` | the separate assembler files of the Bink decoder in portable C: the processor test and the groups of four pixels, written with the C routines of `src/` |
| `granny/win32.cpp` | clock, files and memory of the library on those of the port |

- A handle is a number of 32 bits, as in the original; it is counted up by steps that depend on the address of the object, so handles differ from run to run. That has no meaning.
- The game asks only for textures of format 0; the one Bink picture of the game (`models/e02/world/club_table.grn`, 8 x 8, black) is decoded.
- Visual C++ 6 also catches access violations with `catch (...)`. No newer compiler does, so a damaged .grn file, which the original refuses, could end the program. All 760 files of the game are read without that.
- `tests/granny.py` compares models, bones, poses, skinned vertices, normals, rays and attachments with a reader of its own for the sections of the files.

## Oddities of the original

Found by playing (`port/tests/play.py`); all lie in functions that equal the original, or in its data, and stay.

- `e01_intro`: `script_entity_e::run_script` removes one animation twice, so the log has one "GrannyInvalidHandle".
- Links back ("start") to missing maps or places: e02p03_a01, e03p03_a02, e05p03_a02, e08p03_a01. `area_switch3` in e03p01_a02 has no volume.
- `barrel8` in e04p02_a02 begins below the floor and falls for ever.
- A jump key that was bound anew keeps the old key too after a restart. After F1 in a level the main menu lies behind the help. More than 400 health fills all ammunition, once.

## Stand-ins

- Drives and CD in `windows.h`: there are none, so the check finds no disc (next section).

## The edits of GOG

`src/` is the code before two edits that GOG made to the finished `duke_base.dll` (`config/oracles.json`, `post_link_edits`). The port makes the same two in its copies (`port/overlay.json`, the entry
with that reason), as the owner of the project decided on 2026-12-23: the CD check is turned round (0xe0f2f), so the game starts without a disc, and one call at the start of the fight with the pig's
helicopter is gone (0x969b). Nothing else is changed about the check.

## What stays out of src/

The first survey found about 330 places that 64 bits read differently. On 2026-12-23 the 250 of them that also make the reconstruction better went into `src/`: real types of members instead of
`int` and `char[]`, `offsetof` and `sizeof` instead of numbers, `va_list`, the return types the host really has. No byte of the machine code changed. On 2026-12-26 five more sizes followed (`SURVEY.md`).

`port/overlay.json` keeps the rest, because it says nothing about the original: `ptrdiff_t` and `size_t` for distances and addresses, the variable of a `for` used behind the loop (valid in Visual C++ 6),
casts that newer compilers ask for, packing of the mesh tables. `tools/check_changes.py` compiles all units with Visual C++ 6 both ways and shows that these keep the machine code too,
except the entries marked `port_only`: those that pass a `dstring_t` through `...`, the edits of GOG, and what changes the picture ("Screen and time").

**Data of a draw.** The engine gives new arrays with each draw, about 250 times in a frame. In OpenGL 3.3 they are copied into a mapped buffer. In OpenGL ES the driver reads them where they are (no buffer, no vertex array object):
on a Samsung S24 Ultra (Adreno 750) each `glMapBufferRange` slept about 0.9 ms, though unsynchronized, which gave 3 to 4 frames in a second. Measured there in e01p01_a01, waiting per 60 frames: 13,315 ms mapped, 5 ms from memory,
5 ms with one buffer that stays mapped (needs `EXT_buffer_storage`). Now 120 frames in a second at 3120x1440, none late in 12 seconds. An emulator shows nothing of this: it uses the driver of the PC.
