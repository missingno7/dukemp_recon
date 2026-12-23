// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/random_light_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_on_value = 1.0f;
static const float def_off_value = 0.0f;
static const float def_off_delay_min = 0.4f;
static const float def_off_delay_max = 0.6f;
static const float def_on_delay_min = 0.1f;
static const float def_on_delay_max = 0.3f;
static const bool def_start_on = true;

evalue_def_t random_light_e::evd_on_value = { &light_e::evd_separate_map, "on_value", 0, &def_on_value, ET_REAL, 0x0, 4, -1, offsetof(random_light_e, on_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_off_value = { &random_light_e::evd_on_value, "off_value", 0, &def_off_value, ET_REAL, 0x0, 4, -1, offsetof(random_light_e, off_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_off_delay_min = { &random_light_e::evd_off_value, "off_delay_min", 0, &def_off_delay_min, ET_REAL, 0x0, 4, -1, offsetof(random_light_e, off_delay_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_off_delay_max = { &random_light_e::evd_off_delay_min, "off_delay_max", 0, &def_off_delay_max, ET_REAL, 0x0, 4, -1, offsetof(random_light_e, off_delay_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_on_delay_min = { &random_light_e::evd_off_delay_max, "on_delay_min", 0, &def_on_delay_min, ET_REAL, 0x0, 4, -1, offsetof(random_light_e, on_delay_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_on_delay_max = { &random_light_e::evd_on_delay_min, "on_delay_max", 0, &def_on_delay_max, ET_REAL, 0x0, 4, -1, offsetof(random_light_e, on_delay_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_start_on = { &random_light_e::evd_on_delay_max, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(random_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

random_light_e::random_light_e()
{
	on_value = def_on_value;
	off_value = def_off_value;
	off_delay_min = def_off_delay_min;
	off_delay_max = def_off_delay_max;
	on_delay_min = def_on_delay_min;
	on_delay_max = def_on_delay_max;
	start_on = true;
	field_a9c = 10.0f;
	mass.separate_map = 1;
	regp(&activate, "activate");
	activate.assign(PA_input);
}

random_light_e::~random_light_e()
{
}

void random_light_e::system()
{
	entity_t::system();
}

void random_light_e::handler()
{
	double delta = server->loc_tdelta;
	light_e::handler();
	if (activate.value) {
		field_a9c -= (float)delta;
		if (field_a9c < 0.0f) {
			field_aa0 ^= 1;
			if (field_aa0)
				field_a9c = ((float (*)())sys_rand)() * (on_delay_max - on_delay_min) + on_delay_min;
			else
				field_a9c = ((float (*)())sys_rand)() * (off_delay_max - off_delay_min) + off_delay_min;
		}
		if (field_aa0) {
			mass.scale = (int)(on_value * 65535.0);
			flare_power = on_value;
			change++;
		} else {
			mass.scale = (int)(off_value * 65535.0);
			flare_power = off_value;
			change++;
		}
	} else {
		mass.scale = 0;
		change++;
	}
}

evalue_def_t *random_light_e::get_evalue_root()
{
	return &evd_start_on;
}

const char *random_light_e::get_classname()
{
	return "random_light";
}

void random_light_e::init()
{
	light_e::init();
	activate.receive(sid, uid, start_on);
	field_aa0 = true;
	mass.scale = (int)(on_value * 65535.0f);
	flare_power = on_value;
	field_a9c = ((float (*)())sys_rand)() * (on_delay_max - on_delay_min) + on_delay_min;
}

void random_light_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	char value = activate.value;
	vfs_write(file, &value, 1);
	value = field_aa0;
	vfs_write(file, &value, 1);
	vfs_write(file, &field_a9c, 4);
}

void random_light_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	char value;
	vfs_read(file, &value, 1);
	activate.value = value;
	vfs_read(file, &value, 1);
	field_aa0 = value;
	vfs_read(file, &field_a9c, 4);
}
