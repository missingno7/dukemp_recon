// Property records of area_force_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class area_force_e : public class_1379c8 { public: static evalue_def_t evd_direction, evd_power, evd_force_type, evd_ground_factor, evd_air_factor, evd_affect_player, evd_affect_monsters, evd_affect_particles, evd_affect_debris, evd_affect_decals, evd_falloff_dist; };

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
evalue_def_t area_force_e::evd_power = { &area_force_e::evd_direction, "power", 0, &def_power, ET_INT, 0x0, sizeof(int), -1, 0xb60, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_force_e::evd_force_type = { &area_force_e::evd_power, "force_type", 0, &def_force_type, ET_ENUM, 0x0, sizeof(int), -1, 0xb5c, -1, -1, 0, ME_INT, (void *)enum_force_type };
evalue_def_t area_force_e::evd_ground_factor = { &area_force_e::evd_force_type, "ground_factor", 0, &def_ground_factor, ET_INT, 0x0, sizeof(int), -1, 0xb68, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_force_e::evd_air_factor = { &area_force_e::evd_ground_factor, "air_factor", 0, &def_air_factor, ET_INT, 0x0, sizeof(int), -1, 0xb6c, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_force_e::evd_affect_player = { &area_force_e::evd_air_factor, "affect_player", 0, &def_affect_player, ET_BOOL, 0x0, 1, -1, 0xb70, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_monsters = { &area_force_e::evd_affect_player, "affect_monsters", 0, &def_affect_monsters, ET_BOOL, 0x0, 1, -1, 0xb71, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_particles = { &area_force_e::evd_affect_monsters, "affect_particles", 0, &def_affect_particles, ET_BOOL, 0x0, 1, -1, 0xb72, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_debris = { &area_force_e::evd_affect_particles, "affect_debris", 0, &def_affect_debris, ET_BOOL, 0x0, 1, -1, 0xb73, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_decals = { &area_force_e::evd_affect_debris, "affect_decals", 0, &def_affect_decals, ET_BOOL, 0x0, 1, -1, 0xb74, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_falloff_dist = { &area_force_e::evd_affect_decals, "falloff_dist", 0, &def_falloff_dist, ET_INT, 0x0, sizeof(int), -1, 0xb64, -1, -1, 0, ME_INT, 0 };
