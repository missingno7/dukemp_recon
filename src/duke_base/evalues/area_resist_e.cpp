// Property records of area_resist_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class area_resist_e : public class_1379c8 { public: static evalue_def_t evd_resistance, evd_ground_factor, evd_air_factor, evd_falloff_dist; };

static const int def_resistance = 50;
static const int def_falloff_dist = 0;
static const int def_ground_factor = 100;
static const int def_air_factor = 100;

evalue_def_t area_resist_e::evd_resistance = { class_1379c8::last_evalue_def(), "resistance", 0, &def_resistance, ET_INT, 0x0, sizeof(int), -1, 0xb5c, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_resist_e::evd_ground_factor = { &area_resist_e::evd_resistance, "ground_factor", 0, &def_ground_factor, ET_INT, 0x0, sizeof(int), -1, 0xb64, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_resist_e::evd_air_factor = { &area_resist_e::evd_ground_factor, "air_factor", 0, &def_air_factor, ET_INT, 0x0, sizeof(int), -1, 0xb68, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_resist_e::evd_falloff_dist = { &area_resist_e::evd_air_factor, "falloff_dist", 0, &def_falloff_dist, ET_INT, 0x0, sizeof(int), -1, 0xb60, -1, -1, 0, ME_INT, 0 };
