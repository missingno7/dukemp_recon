# Touch controls

Wish of the owner (2026-12-23): better than the controls of the earlier recompilation; what is on the screen depends on the situation, never more buttons than are needed.
State: built. `include/touch_situation.h` asks the game what the player can do, `engine/touch.cpp` shows the controls for it, `render.cpp` draws them. Feel and reach have not been judged on a phone.

## What the official iOS version teaches

From public reviews and store pages only (our copy of the app is a cracked one and is not analysed). It had an eight-way pad on the left and fire, weapon change, jump and pipe bomb on the right.
Criticised: clutter, directions and buttons that do not react as meant, jumps and jump-kicks hard on phones, little room for thumbs on screens without border, no look or zoom.
Added later on demand: size, transparency and position of the controls; gamepads. No source mentions buttons that change with the situation.

## Rules

1. The game decides what is shown, not a guess from the picture: the controls read the state of the player and of the areas around, and never write to them. They only drive the impulses of input.cfg.
   Three things have no impulse and use what the keyboard uses: Escape for the menu, Space to skip a film, the command `weap N` (keys 1 to 8 in input.cfg; the game itself gives it for the impulses `prev` and `next`).
2. Never move a button under a finger: jump and fire have fixed places. A button that a finger holds stays until it is let go.
3. A button appears at once when it can be used. It stays 0.6 s longer than it is of use and then fades for 0.3 s, so that it does not flicker at the edge of an area.
4. The touch area is a third larger than the picture. Left half: the pad appears where the thumb lands and follows it. Controls keep clear of notches and gesture edges.
5. Jump and kick lie so that the thumb can slide from one to the other: jump-kicks were the hardest move on phones.
6. A gamepad hides everything.

## What is shown when

`field_b7c` of `actor_player_e` is the number of the state; each state is a class `player_state_N_t` in `src/duke_base/classes/player_state_N.cpp`. All of this is read from the source of `src/`; names of states are ours.

| Situation | Known from | Shown |
|---|---|---|
| On the ground, in the air | state 3 (kicks: 14, 15) | pad, jump, fire, kick; no kick while crouching |
| Pipe bombs | weapon 1 owned and `vf_138(weapon_ammo[1]) > 0`, or bombs lie in the level | + pipe bomb |
| Another weapon to choose | `have_weapon`, and `ammo` for one shot (rule of `actor_player_e::sub_7e280`) | + one weapon button: tap or right = next, left = the one before, up = list with a fixed place for each |
| Ladder | state 6 | pad, jump, fire |
| Monkey bars | state 10 | pad, jump, fire |
| Hanging on an edge | state 8 | pad, jump |
| Ropes of the porkchopper | state 13 | pad, fire |
| Jetpack | state 12 | pad, fire, jump with another picture: it throws the jetpack away |
| Duke moves by himself: onto a track, to a ladder, into a teleporter, up an edge, at a switch | states 4, 5, 7, 9, 11 | pad (what the thumb holds counts right after); "use" at a switch that must be held |
| At something that waits for the player | see below | + "use": a hand, a door with an arrow, or a ladder |
| Looks at a babe, caught by a gator | states 1, 2 | menu button only |
| Menu, dialog | bindings of the game off (`inp_game_keys`) | the finger is the pointer; in the menu also the button for the places |
| Film, loading, death | state 0, `field_a14`, `health`, `field_534` of the game process | nothing, or one button: skip when `skipable_script` is set, continue when a view waits for a key |
| Looking around | 0.6 s without an action in the states 3, 6, 8, 10 | + small eye; held, the directions turn the camera |

Pipe bomb and weapon are shown in the states 3 to 17 but 9, because `actor_player_e::c_handler` reads their impulses itself, whatever the state.

## What the source says

**Impulses.** `actor_player_e::process_input` turns the impulses 0x65 to 0x70 into the bits of `field_e00` (enum `player_input_t`); `field_e04` has those of the frame before.

| State | reads (`vf_16`, `think`) |
|---|---|
| 0, 1, 2, 14, 15 | nothing; 14 and 15 return to 3 after the kick |
| 3 | left, right, up, down; jump (new press; again in the air); fire; kick (new press, not when crouched, `field_c10 == 4`; from a run the sliding kick) |
| 4, 5, 7, 9 | nothing |
| 6 | up, down; left and right turn, or let go; fire while he does not climb; jump. No kick |
| 8 | up climbs, down lets go, jump, left and right away from the edge let go. No fire, no kick |
| 10 | left, right, up (held: legs up), down lets go, jump, fire while he hangs still. No kick |
| 11 | up, held, and only for `switch_type` 0 ("Manual Buzzer") |
| 12 | left, right, up (thrust), fire, jump (throws it away). No down, no kick |
| 13 | up, down, left, right, fire. No jump, no kick |
| 16, 17 (cheats) | directions, fire; 17 also jump |

**Areas.** `player_state_3_t::vf_18` goes through the entities around the player. All that waits for him waits for **up**; there is no impulse "use" ("Activate / Use" is the text for up in the menu of the controls).

| What | Condition |
|---|---|
| Switch, `area_switch_e` with `vf_115()` | a new press of up. Types 4 to 7 act by themselves |
| Teleporter, `area_teleport_e` with `effect_type` 0 | a new press of up, on the ground. The others act by themselves |
| Track into the picture, `game_track_auto_e::vf_122` | a new press of up on the ground, or of down when it leads to the camera |
| Lock and babe, `activated_item_e` | up, on the ground, nearer than 60 |
| Ladder, `area_ladder_e::sub_9a460` | up while the head is in the area; a new press of down when the ladder is below. While he falls, some hold him by themselves |
| Door, `slide_door_e`, `hinged_door_e` | no key: switches and areas move them |

To ask without a change: `player_state_3_t::sub_86970`, the question of the game for its green hint arrows, for all but ladders; for a ladder `vf_110`, `inside` and `sub_9a360`. They only read, and bring cached matrices up to date as the game itself does.
"use" and the pad share the impulse up. When the thumb already holds up, "use" lets it go for one frame of the game, because most of these want a new press.

**Aiming.** `player_state_t::get_fire_dir` knows only the way Duke looks and straight up (up held); crouched he shoots lower. There are no diagonals, so the pad is enough.

**Where the plan was wrong**

- Doors wait for nothing; what looked like a door is a track into the picture. There is one "use" for all.
- `ammo[1]` alone does not decide about the pipe bomb: with none left the same impulse explodes those that lie around (`sub_7f090`).
- Kick does nothing on ladders, bars, edges, ropes and with the jetpack, fire nothing on an edge, jump nothing on the ropes.
- Weapon and pipe bomb work in states in which Duke cannot fire.
- "Skip" exists for one film only: `script_entity_e::skipable` is set in the level `e01_intro` alone. Death continues by itself (`field_e0c`), loading too.
- Some views do wait for a key while the bindings are on, so that a finger is no pointer there: the story in `e01_intro` ("press any key", `ui_hdl_security_cam_e`) and cameras with `manual_release` that take the control away
  (`security_camera_e::c_handler`). They get the button "continue"; when nothing else is offered a tap anywhere does the same.
- The results of a part and the story after them (`ui_hdl_part_end_e`) wait for a key in the same way, and are not a view of a camera: the first plan missed them, and no finger could leave them. They have the same button and the same tap.
- Jump with the jetpack throws it away. The button keeps its place but has its own picture.

**Menus.** A finger points and clicks at once, a mouse one after the other. NEW GAME, OPTIONS and HELP of the main menu (`ui_button_group_e`) open when something points at them, and the choices then lie under the finger.
So a touch only points at first; it clicks three frames of the game later, unless such a line has opened under it. One touch opens, the next one chooses. Everything else still takes one touch, sliders can be dragged.

## Settings

The button with three sliders at the top right of the menu opens a page: every control can be dragged to its place, and eight buttons stand for smaller, larger, fainter, stronger, mirrored for the left hand, always
show everything, everything as it was, done. The settings are variables of the engine and are kept in its `config.cfg`: `touch_size`, `touch_alpha` (percent), `touch_mirror`, `touch_all`, `touch_at_NAME` (place).

## Tests

`tests/run.py touch`: each control gives its impulse and no other; a level or place for each row of the table but those named below, with exactly the expected controls; a held button survives a change of the situation;
no flicker at the edge of an area; slide from jump to kick; choice of weapons; the page for the places. The script words `offers`, `look` and `put` of `engine/check.cpp` are for this.

Without a scene: the ropes of the porkchopper, a switch that is held (no level has one: `switch_type` 0 stands in no `world.scr`), bombs that lie around with none left, states 1 and 2, a ladder below.

Only a phone can show: reach and size for thumbs, whether the pad follows well, whether a slide from jump to kick is easy, delay, edges for gestures, legibility in the sun.
