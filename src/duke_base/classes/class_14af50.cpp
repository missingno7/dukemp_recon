// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_14af50.h"
#include "game/gen/game_module_t.h"

static vec3_t def_position(0.0f, 0.0f, 0.0f);

evalue_def_t class_14af50::evd_position = { &world_e::evd_path, "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };

class_14af50::class_14af50()
{
	type |= 0x10000;
	mass.physics = 0;
	field_b00 = 0;
	mass.steady = 1;
}
