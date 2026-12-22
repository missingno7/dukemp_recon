// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/firework_e.h"
#include "game/gen/game_module_t.h"

const char *classname_firework = "firework";

firework_e::~firework_e()
{
}

void firework_e::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
	sub_68c80();
}
