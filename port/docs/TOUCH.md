# Touch controls: design

Wish of the owner (2026-12-23): better than the controls of the earlier recompilation; what is on the screen depends on the situation, never more buttons than are needed.
State: plan. `engine/touch.cpp` today shows a cross and eight buttons all the time.

## What the official iOS version teaches

From public reviews and store pages only (our copy of the app is a cracked one and is not analysed). It had an eight-way pad on the left and fire, weapon change, jump and pipe bomb on the right.
Criticised: clutter, directions and buttons that do not react as meant, jumps and jump-kicks hard on phones, little room for thumbs on screens without border, no look or zoom.
Added later on demand: size, transparency and position of the controls; gamepads. No source mentions buttons that change with the situation.

## Rules

1. The game decides what is shown, not a guess from the picture: the controls read the state of the player and of the areas around, and never write to them. They only drive the impulses of input.cfg, as now.
2. Never move a button under a finger: jump and fire have fixed places. Only the secondary places change. A button that a finger holds stays until it is let go.
3. A button appears at once when it can be used and fades out late, so that it does not flicker at the edge of an area.
4. The touch area is larger than the picture. Left half: the pad appears where the thumb lands and follows it. Controls keep clear of notches and gesture edges.
5. Jump and kick lie so that the thumb can slide from one to the other: jump-kicks were the hardest move on phones.
6. A gamepad hides everything (works today).

## What is shown when

| Situation | Known from | Shown |
|---|---|---|
| Walking | state of the player | pad, jump, fire, kick |
| Pipe bombs in the bag | `ammo[1]` of the player's record | + pipe bomb |
| More than one weapon | weapons of the player | + one weapon button: tap for the next, swipe to choose |
| Ladder, monkey bars, hanging on an edge | `PS_climb_*`, `PS_monkey_*`, `PS_hang_*` | pad and what the state accepts |
| Jetpack | `PS_jetpack_idle` | pad, fire, what the state accepts |
| Within an area that waits for a key (switch, door, teleporter) | `area_switch_e` and its relatives | + one "use" button that drives the impulse the area waits for |
| Menu, dialog | bindings of the game off | only the finger as pointer |
| Cut scene, loading, death | state of the game | only skip or continue, if the game accepts it |
| Looking around | standing still | small, fades out while moving |

## To find out in the source before writing code

- which impulses each state of the player reads (`player_state_*_t`), so that a button is hidden only where it does nothing
- which impulse the areas wait for, and how to ask them without changing them
- whether aiming in eight directions needs more than the pad

## Settings

Size, transparency, mirrored for left-handers, place of each control by dragging, "always show everything".

## Tests

Extend the check `touch` in `tests/run.py`: for each row of the table a scene, with the expected set of controls; a held button survives a change of the situation; no flicker at the edge of an area.
Feel and reach can only be judged on a phone.
