// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ramp_light_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_on_value = 1.0f;
static const float def_off_value = 0.0f;
static const float def_on_delay = 2.0f;
static const float def_off_delay = 2.0f;
static const float def_rise_time = 5.0f;
static const float def_fall_time = 5.0f;
static const bool def_start_on = true;

evalue_def_t ramp_light_e::evd_on_value = { &light_e::evd_separate_map, "on_value", 0, &def_on_value, ET_REAL, 0x0, 4, -1, offsetof(ramp_light_e, on_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t ramp_light_e::evd_off_value = { &ramp_light_e::evd_on_value, "off_value", 0, &def_off_value, ET_REAL, 0x0, 4, -1, offsetof(ramp_light_e, off_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t ramp_light_e::evd_on_delay = { &ramp_light_e::evd_off_value, "on_delay", 0, &def_on_delay, ET_REAL, 0x0, 4, -1, offsetof(ramp_light_e, on_delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t ramp_light_e::evd_off_delay = { &ramp_light_e::evd_on_delay, "off_delay", 0, &def_off_delay, ET_REAL, 0x0, 4, -1, offsetof(ramp_light_e, off_delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t ramp_light_e::evd_rise_time = { &ramp_light_e::evd_off_delay, "rise_time", 0, &def_rise_time, ET_REAL, 0x0, 4, -1, offsetof(ramp_light_e, rise_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t ramp_light_e::evd_fall_time = { &ramp_light_e::evd_rise_time, "fall_time", 0, &def_fall_time, ET_REAL, 0x0, 4, -1, offsetof(ramp_light_e, fall_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t ramp_light_e::evd_start_on = { &ramp_light_e::evd_fall_time, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(ramp_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

ramp_light_e::ramp_light_e()
{
	on_value = def_on_value;
	off_value = def_off_value;
	on_delay = def_on_delay;
	off_delay = def_off_delay;
	rise_time = def_rise_time;
	fall_time = def_fall_time;
	start_on = true;
	field_b04 = 0.0f;
	mass.separate_map = 1;
	regp(&activate, "activate");
	activate.assign(PA_input);
}

ramp_light_e::~ramp_light_e()
{
}

void ramp_light_e::handler()
{
	light_e::handler();
	float &timer = field_b04;
	float time = timer + (float)server->loc_tdelta;
	int state = field_b08;
	timer = time;
	float level;
	switch (state) {
	case 0:
		mass.scale = (int)(on_value * 65535.0);
		change++;
		if (field_b04 > on_delay) {
			field_b08 = 3;
			field_b04 -= on_delay;
		}
		break;
	case 1:
		mass.scale = (int)(off_value * 65535.0);
		change++;
		if (field_b04 > off_delay && activate.value) {
			field_b08 = 2;
			field_b04 -= off_delay;
		}
		break;
	case 2:
		level = __min(1.0f, (on_value - off_value) * (time / rise_time));
		mass.scale = (int)((level + off_value) * 65535.0f);
		change++;
		if (field_b04 > rise_time) {
			field_b08 = 0;
			field_b04 -= rise_time;
		}
		break;
	case 3:
		level = __min(1.0f, (on_value - off_value) * (time / fall_time));
		mass.scale = (int)((on_value - level) * 65535.0f);
		change++;
		if (field_b04 > fall_time) {
			field_b08 = 1;
			field_b04 -= fall_time;
		}
		break;
	}
	flare_power = mass.scale * (1.0f / 65535.0f);
}

evalue_def_t *ramp_light_e::get_evalue_root()
{
	return &evd_start_on;
}

const char *ramp_light_e::get_classname()
{
	return "ramp_light";
}

void ramp_light_e::init()
{
	light_e::init();
	mass.scale = (int)(on_value * 65535.0);
	flare_power = on_value;
	field_b08 = 0;
	activate.receive(sid, uid, start_on);
}

void ramp_light_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	char value = activate.value;
	vfs_write(file, &value, 1);
	vfs_write(file, &field_b04, 4);
	vfs_write(file, &field_b08, 4);
}

void ramp_light_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	char value;
	vfs_read(file, &value, 1);
	activate.value = value;
	vfs_read(file, &field_b04, 4);
	vfs_read(file, &field_b08, 4);
}

void ramp_light_e::system()
{
	entity_t::system();
}



