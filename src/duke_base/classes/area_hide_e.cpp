// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/area_hide_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include <stddef.h>

const char *classname_area_hide = "area_hide";

static const int def_hide_type = 0;
static const char *enum_hide_type[] = { "When crouched", (const char *)0, "When still", (const char *)1, "Always", (const char *)2, 0 };

evalue_def_t area_hide_e::evd_hide_type = { class_1379c8::last_evalue_def(), "hide_type", 0, &def_hide_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_hide_e, hide_type), -1, -1, 0, ME_INT, (void *)enum_hide_type };

area_hide_e::area_hide_e()
{
	hide_type = 0;
}

area_hide_e::~area_hide_e()
{
}
