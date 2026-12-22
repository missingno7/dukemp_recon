// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_ice_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_area_ice = "area_ice";

static const int def_icyness = 50;
static const int def_falloff_dist = 0;

evalue_def_t area_ice_e::evd_icyness = { class_1379c8::last_evalue_def(), "icyness", 0, &def_icyness, ET_INT, 0x0, sizeof(int), -1, offsetof(area_ice_e, icyness), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_ice_e::evd_falloff_dist = { &area_ice_e::evd_icyness, "falloff_dist", 0, &def_falloff_dist, ET_INT, 0x0, sizeof(int), -1, offsetof(area_ice_e, falloff_dist), -1, -1, 0, ME_INT, 0 };

area_ice_e::area_ice_e()
{
	multiplier.assign(PA_input);
	multiplier.set_type(PT_analog);
	multiplier.value = 100;
	regp(&multiplier, "multiplier");
	icyness = 50;
	falloff_dist = 0;
}

area_ice_e::~area_ice_e()
{
}
