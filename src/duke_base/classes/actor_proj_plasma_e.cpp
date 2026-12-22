// Generated from the original by tools/classgen.py; names: see the header.
#include "game/gen/actor_proj_plasma_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_plasma = "actor_proj_plasma";

void actor_proj_plasma_e::draw(const vec3_t &a1)
{
	if (!field_bdc && field_27d0 <= 0) {
		actor_model_e::draw(a1);
		switch (field_be0) {
		case 0:
			sub_4e8f0();
			sub_4ead0();
			sub_4e6b0();
			return;
		case 1:
			sub_4ecc0();
			sub_4eb30();
			sub_4ebf0();
			return;
		case 2:
			sub_4ebf0();
			return;
		default:
			return;
		}
	}
}
