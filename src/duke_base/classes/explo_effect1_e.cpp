// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/explo_effect1_e.h"
#include "game/gen/game_module_t.h"

const char *classname_explo_effect1 = "explo_effect1";

void explo_effect1_e::draw(const vec3_t &a1)
{
	entity_t::draw(a1);
	sub_d0e80();
	if (field_b74 == true) {
		sub_d0620();
	}
}
