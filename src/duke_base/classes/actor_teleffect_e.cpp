// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_teleffect_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_teleffect = "actor_teleffect";

actor_teleffect_e::~actor_teleffect_e()
{
}

void actor_teleffect_e::draw(const vec3_t &a1)
{
	if (field_a98 > 0.0 && field_a64) {
		update_transforms();
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		sub_74f50();
		sub_74d90();
		sub_74df0();
		rend_pop();
	}
}
