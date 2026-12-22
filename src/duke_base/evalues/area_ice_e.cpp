// Property records of area_ice_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class area_ice_e : public class_1379c8 { public: static evalue_def_t evd_icyness, evd_falloff_dist; };

static const int def_icyness = 50;
static const int def_falloff_dist = 0;

evalue_def_t area_ice_e::evd_icyness = { class_1379c8::last_evalue_def(), "icyness", 0, &def_icyness, ET_INT, 0x0, sizeof(int), -1, 0xb5c, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_ice_e::evd_falloff_dist = { &area_ice_e::evd_icyness, "falloff_dist", 0, &def_falloff_dist, ET_INT, 0x0, sizeof(int), -1, 0xb60, -1, -1, 0, ME_INT, 0 };
