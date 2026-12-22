// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/help_area_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_help_area = "help_area";

static bool def_show_multiple = true;
static float def_display_time = 2.0f;
static int def_hint_level = 0;
static bool def_pause_game = false;

evalue_def_t help_area_e::evd_message = { class_1379c8::last_evalue_def(), "message", 0, "", ET_STRING, 0x0, 256, -1, offsetof(help_area_e, message), -1, -1, 0, ME_STRING, 0 };
evalue_def_t help_area_e::evd_hint_level = { &help_area_e::evd_message, "hint_level", 0, &def_hint_level, ET_INT, 0x0, sizeof(int), -1, offsetof(help_area_e, hint_level), -1, -1, 0, ME_INT, 0 };
evalue_def_t help_area_e::evd_show_multiple = { &help_area_e::evd_hint_level, "show_multiple", 0, &def_show_multiple, ET_BOOL, 0x0, 1, -1, offsetof(help_area_e, show_multiple), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t help_area_e::evd_display_time = { &help_area_e::evd_show_multiple, "display_time", 0, &def_display_time, ET_REAL, 0x0, 4, -1, offsetof(help_area_e, display_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t help_area_e::evd_pause_game = { &help_area_e::evd_display_time, "pause_game", 0, &def_pause_game, ET_BOOL, 0x0, 1, -1, offsetof(help_area_e, pause_game), -1, -1, 0, ME_BOOL, 0 };

help_area_e::~help_area_e()
{
}

void help_area_e::store_user_state(void *a1)
{
	int v1 = 1;
	class_1379c8::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_bff, 1);
}

void help_area_e::restore_user_state(void *a1)
{
	class_1379c8::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_bff, 1);
}

void help_area_e::destroy()
{
	entity_t::destroy();
}
