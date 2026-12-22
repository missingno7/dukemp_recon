// First draft by tools/classgen.py, maintained by hand; names: see the header.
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
