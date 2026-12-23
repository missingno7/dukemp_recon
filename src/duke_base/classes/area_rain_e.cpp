// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/area_rain_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/particle_rain_e.h"
#include <stdlib.h>
#include <stddef.h>

const char *classname_area_rain = "area_rain";
static const char *drops_classname = "particle_rain";	// a copy of its own: the original does not use classname_particle_rain here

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

area_rain_e::area_rain_e()
{
	num_drops = def_num_drops;
	ramp_up = def_ramp_up;
	ramp_down = def_ramp_down;
	field_b04 = false;
	mass.c_rotation = def_direction;
	speed = def_speed;
}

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

void area_rain_e::sub_9b620()
{
	vec3_t range[2];
	update_transforms();
	get_range(&range[0], &range[1]);
	mult_point_matrixf(&range[0], &range[0], &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	mult_point_matrixf(&range[1], &range[1], &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	if (num_drops > 0) {
		particle_rain_e *rain = (particle_rain_e *)game_module->sub_e9120(server, drops_classname, 0);
		if (rain) {
			char buffer[12];
			rain->set_value("max_particles", 0, _itoa(num_drops, buffer, 10));
			rain->set_value("bitmap", 0, "shaders/e01/rain.shd");
			rain->ramp_up = ramp_up;
			rain->ramp_down = ramp_down;
			rain->init();
			rain->range_min = range[0];
			rain->range_max = range[1];
			rain->floor = range[0][1];
			rain->mass.c_rotation = mass.c_rotation;
			rain->speed = speed;
		}
	}
}

void area_rain_e::c_handler()
{
	entity_t::c_handler();
}

evalue_def_t *area_rain_e::get_evalue_root()
{
	return &evd_speed;
}

const char *area_rain_e::get_classname()
{
	return classname_area_rain;
}
