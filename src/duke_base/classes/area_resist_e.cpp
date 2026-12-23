// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_resist_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include <stddef.h>

const char *classname_area_resist = "area_resist";

static const int def_resistance = 50;
static const int def_falloff_dist = 0;
static const int def_ground_factor = 100;
static const int def_air_factor = 100;

evalue_def_t area_resist_e::evd_resistance = { class_1379c8::last_evalue_def(), "resistance", 0, &def_resistance, ET_INT, 0x0, sizeof(int), -1, offsetof(area_resist_e, resistance), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_resist_e::evd_ground_factor = { &area_resist_e::evd_resistance, "ground_factor", 0, &def_ground_factor, ET_INT, 0x0, sizeof(int), -1, offsetof(area_resist_e, ground_factor), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_resist_e::evd_air_factor = { &area_resist_e::evd_ground_factor, "air_factor", 0, &def_air_factor, ET_INT, 0x0, sizeof(int), -1, offsetof(area_resist_e, air_factor), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_resist_e::evd_falloff_dist = { &area_resist_e::evd_air_factor, "falloff_dist", 0, &def_falloff_dist, ET_INT, 0x0, sizeof(int), -1, offsetof(area_resist_e, falloff_dist), -1, -1, 0, ME_INT, 0 };

area_resist_e::area_resist_e()
{
	multiplier.assign(PA_input);
	multiplier.set_type(PT_analog);
	multiplier.value = 100;
	regp(&multiplier, "multiplier");
	resistance = 50;
	falloff_dist = 0;
	ground_factor = 100;
	air_factor = 100;
}

area_resist_e::~area_resist_e()
{
}

void area_resist_e::vf_111(actor_player_e *player)
{
	float falloff = 1.0f;
	float factor = 1.0f;
	if (area_active.value && vf_110(player)) {
		if ((player->type & 2) && (player->type_user & 4))
			factor = player->on_ground ? ground_factor * 0.01f : air_factor * 0.01f;
		bool has_falloff = falloff_dist > 0;
		if (has_falloff) {
			falloff = 1.0f - player->mass.r_position.dist(mass.r_position) / (falloff_dist * 0.01f);
			if (falloff < 0.0f)
				falloff = 0.0f;
		}
		vec3_t velocity, rotation;
		player->accel_table.eval(&velocity, &rotation);
		double drag = (resistance * 0.01f) * (multiplier.value * 0.01f) * factor * falloff;
		velocity.mul(-drag);
		if (velocity.length_squared() > 0.0001)
			player->set_delta(velocity);
	}
}
