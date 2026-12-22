// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_ice_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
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

void area_ice_e::vf_111(actor_player_e *a1)
{
	float scale = 1.0f;
	if (area_active.value && vf_110(a1)) {
		if (falloff_dist > 0) {
			scale = 1.0f - a1->mass.r_position.dist(mass.r_position) / (falloff_dist * 0.01f);
			if (scale < 0.0f)
				scale = 0.0f;
		}
		if (a1->type_user & 4)
			a1->friction_scale = 1.0f - icyness * scale * 0.01f;
	}
}
