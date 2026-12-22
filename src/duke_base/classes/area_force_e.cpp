// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/area_force_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_area_force = "area_force";

static const int def_power = 10;
static const int def_falloff_dist = 0;
static const int def_ground_factor = 100;
static const int def_air_factor = 100;
static const bool def_affect_player = true;
static const bool def_affect_monsters = true;
static const bool def_affect_particles = false;
static const bool def_affect_debris = false;
static const bool def_affect_decals = false;
static const int def_force_type = 0;
static const char *enum_force_type[] = { "Direct Movement", (const char *)0, "Natural Force", (const char *)1, 0 };
static vec3_t def_direction(0.0f, 0.0f, 0.0f);

evalue_def_t area_force_e::evd_direction = { class_1379c8::last_evalue_def(), "direction", 0, &def_direction, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t area_force_e::evd_power = { &area_force_e::evd_direction, "power", 0, &def_power, ET_INT, 0x0, sizeof(int), -1, offsetof(area_force_e, power), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_force_e::evd_force_type = { &area_force_e::evd_power, "force_type", 0, &def_force_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_force_e, force_type), -1, -1, 0, ME_INT, (void *)enum_force_type };
evalue_def_t area_force_e::evd_ground_factor = { &area_force_e::evd_force_type, "ground_factor", 0, &def_ground_factor, ET_INT, 0x0, sizeof(int), -1, offsetof(area_force_e, ground_factor), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_force_e::evd_air_factor = { &area_force_e::evd_ground_factor, "air_factor", 0, &def_air_factor, ET_INT, 0x0, sizeof(int), -1, offsetof(area_force_e, air_factor), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_force_e::evd_affect_player = { &area_force_e::evd_air_factor, "affect_player", 0, &def_affect_player, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_player), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_monsters = { &area_force_e::evd_affect_player, "affect_monsters", 0, &def_affect_monsters, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_monsters), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_particles = { &area_force_e::evd_affect_monsters, "affect_particles", 0, &def_affect_particles, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_particles), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_debris = { &area_force_e::evd_affect_particles, "affect_debris", 0, &def_affect_debris, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_debris), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_decals = { &area_force_e::evd_affect_debris, "affect_decals", 0, &def_affect_decals, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_decals), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_falloff_dist = { &area_force_e::evd_affect_decals, "falloff_dist", 0, &def_falloff_dist, ET_INT, 0x0, sizeof(int), -1, offsetof(area_force_e, falloff_dist), -1, -1, 0, ME_INT, 0 };

area_force_e::area_force_e()
{
	multiplier.assign(PA_input);
	multiplier.set_type(PT_analog);
	multiplier.value = 100;
	regp(&multiplier, "multiplier");
	force_type = 0;
	falloff_dist = 0;
	affect_particles = false;
	affect_debris = false;
	affect_decals = false;
	power = 10;
	ground_factor = 100;
	air_factor = 100;
	affect_player = true;
	affect_monsters = true;
}

area_force_e::~area_force_e()
{
}
