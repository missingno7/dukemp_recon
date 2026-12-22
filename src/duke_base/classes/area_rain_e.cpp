// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/area_rain_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_area_rain = "area_rain";

static int def_num_drops = 100;
static int def_ramp_up = 100;
static int def_ramp_down = 100;
static int def_speed = 850;
static vec3_t def_direction(-90.0f, 0.0f, 0.0f);

evalue_def_t area_rain_e::evd_num_drops = { class_1379c8::last_evalue_def(), "num_drops", 0, &def_num_drops, ET_INT, 0x0, sizeof(int), -1, offsetof(area_rain_e, num_drops), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_rain_e::evd_ramp_up = { &area_rain_e::evd_num_drops, "ramp_up", 0, &def_ramp_up, ET_INT, 0x0, sizeof(int), -1, offsetof(area_rain_e, ramp_up), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_rain_e::evd_ramp_down = { &area_rain_e::evd_ramp_up, "ramp_down", 0, &def_ramp_down, ET_INT, 0x0, sizeof(int), -1, offsetof(area_rain_e, ramp_down), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_rain_e::evd_direction = { &area_rain_e::evd_ramp_down, "direction", 0, &def_direction, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t area_rain_e::evd_speed = { &area_rain_e::evd_direction, "speed", 0, &def_speed, ET_INT, 0x0, sizeof(int), -1, offsetof(area_rain_e, speed), -1, -1, 0, ME_INT, 0 };

area_rain_e::~area_rain_e()
{
}

void area_rain_e::init()
{
	object_e::init();
	if (area_start_active) {
		sub_9b620();
		field_b04 = true;
	}
}

void area_rain_e::c_handler()
{
	entity_t::c_handler();
}
