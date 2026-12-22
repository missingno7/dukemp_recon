// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_area_ladder = "area_ladder";

extern const char **denum_top_type(void *);
static const char *enum_type[] = { "Perpendicular", (const char *)0, "With track", (const char *)1, "Against track", (const char *)2, 0 };
static int def_top_type = 1;
static int def_type = 0;

evalue_def_t area_ladder_e::evd_type = { class_1379c8::last_evalue_def(), "type", 0, &def_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_ladder_e, type), -1, -1, 0, ME_INT, (void *)enum_type };
evalue_def_t area_ladder_e::evd_top_type = { &area_ladder_e::evd_type, "top_type", 0, &def_top_type, ET_DENUM, 0x0, 4, -1, offsetof(area_ladder_e, top_type), -1, -1, 0, ME_INT, (void *)denum_top_type };

area_ladder_e::area_ladder_e()
{
	type_user |= 64;
	type = def_type;
	top_type = def_top_type;
	field_afc = 0;
}

area_ladder_e::~area_ladder_e()
{
}

void area_ladder_e::edit_init()
{
	entity_base_t::edit_init();
	if (!type) {
		top_type = 0;
	}
}
