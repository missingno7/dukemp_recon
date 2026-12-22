// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_145ea0.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const bool def_outside_lit = false;

evalue_def_t class_145ea0::evd_outside_lit = { &world_e::evd_path, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(class_145ea0, outside_lit), -1, -1, 0, ME_BOOL, 0 };

class_145ea0::class_145ea0()
{
	mass.physics = 0;
	outside_lit = false;
}
