// Directories of the saved state of a map and of the saved games. The pair stands in .data of 114 objects of the original, next to the pointers of
// weapon_states.h and menu_command.h but in changing order (e.g. 0x15bca4, 0x15e2f0, 0x16028c). File and object names are ours.
#ifndef GAME_STATE_DIRS_H
#define GAME_STATE_DIRS_H

static const char *map_dir = "state";
static const char *save_dir = "save";

#endif
