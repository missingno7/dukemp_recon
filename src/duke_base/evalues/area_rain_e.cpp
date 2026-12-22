// Property records of area_rain_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class area_rain_e : public class_1379c8 { public: static evalue_def_t evd_num_drops, evd_ramp_up, evd_ramp_down, evd_direction, evd_speed; };

static int def_num_drops = 100;
static int def_ramp_up = 100;
static int def_ramp_down = 100;
static int def_speed = 850;
static vec3_t def_direction(-90.0f, 0.0f, 0.0f);

evalue_def_t area_rain_e::evd_num_drops = { class_1379c8::last_evalue_def(), "num_drops", 0, &def_num_drops, ET_INT, 0x0, sizeof(int), -1, 0xaf4, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_rain_e::evd_ramp_up = { &area_rain_e::evd_num_drops, "ramp_up", 0, &def_ramp_up, ET_INT, 0x0, sizeof(int), -1, 0xaf8, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_rain_e::evd_ramp_down = { &area_rain_e::evd_ramp_up, "ramp_down", 0, &def_ramp_down, ET_INT, 0x0, sizeof(int), -1, 0xafc, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_rain_e::evd_direction = { &area_rain_e::evd_ramp_down, "direction", 0, &def_direction, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t area_rain_e::evd_speed = { &area_rain_e::evd_direction, "speed", 0, &def_speed, ET_INT, 0x0, sizeof(int), -1, 0xb00, -1, -1, 0, ME_INT, 0 };
