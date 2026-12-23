// Command that opens the main menu. 206 of the 318 objects of the module hold this pointer in .data, in every order with the pointers of
// weapon_states.h and state_dirs.h: a static object in a header of its own (e.g. 0x15bcac, 0x15e2f8, 0x160d08). File and object names are ours.
#ifndef GAME_MENU_COMMAND_H
#define GAME_MENU_COMMAND_H

static const char *main_menu_command = "ui s menu_main:screen:ui_hdl_mainmenu ui/scripts/scr_mmenu.sc";

#endif
