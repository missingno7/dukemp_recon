// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/stairs_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_stairs = "stairs";

static const bool def_outside_lit = true;

evalue_def_t stairs_e::evd_outside_lit = { class_145ea0::last_evalue_def(), "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(stairs_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

stairs_e::~stairs_e()
{
}

void stairs_e::init()
{
	object_e::init();
	sub_c2c40();
}
