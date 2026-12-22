// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/area_cold_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

const char *classname_area_cold = "area_cold";

area_cold_e::area_cold_e()
{
	field_c54 = 0;
	field_c58 = 0;
}

area_cold_e::~area_cold_e()
{
}

void area_cold_e::destroy()
{
	entity_t::destroy();
	if (field_c54) {
		ci_dec_refs(field_c54);
	}
	field_c54 = 0;
}
