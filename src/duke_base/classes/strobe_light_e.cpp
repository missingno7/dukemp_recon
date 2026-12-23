// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/strobe_light_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_on_value = 1.0f;
static const float def_off_value = 0.0f;
static const float def_frequency = 10.0f;
static const bool def_start_on = true;

evalue_def_t strobe_light_e::evd_on_value = { &light_e::evd_separate_map, "on_value", 0, &def_on_value, ET_REAL, 0x0, 4, -1, offsetof(strobe_light_e, on_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t strobe_light_e::evd_off_value = { &strobe_light_e::evd_on_value, "off_value", 0, &def_off_value, ET_REAL, 0x0, 4, -1, offsetof(strobe_light_e, off_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t strobe_light_e::evd_frequency = { &strobe_light_e::evd_off_value, "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, offsetof(strobe_light_e, frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t strobe_light_e::evd_start_on = { &strobe_light_e::evd_frequency, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(strobe_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

strobe_light_e::strobe_light_e()
{
	on_value = def_on_value;
	off_value = def_off_value;
	start_on = true;
	frequency = def_frequency;
	field_a8c = 0;
	mass.separate_map = 1;
	regp(&activate, "activate");
	activate.assign(PA_input);
}

strobe_light_e::~strobe_light_e()
{
}

void strobe_light_e::system()
{
	entity_t::system();
}

evalue_def_t *strobe_light_e::get_evalue_root()
{
	return &evd_start_on;
}

const char *strobe_light_e::get_classname()
{
	return "strobe_light";
}

void strobe_light_e::handler()
{
	light_e::handler();
	if (frequency != 0.0f) {
		field_a8c += (float)server->loc_tdelta;
		while (field_a8c > period) {
			field_a8c -= period;
			field_a90 = !field_a90;
		}
		if (field_a90 && activate.value) {
			mass.scale = (int)(on_value * 65535.0f);
			flare_power = on_value;
			change++;
		} else {
			mass.scale = (int)(off_value * 65535.0f);
			flare_power = off_value;
			change++;
		}
	}
}

void strobe_light_e::init()
{
	light_e::init();
	mass.scale = (int)(on_value * 65535.0f);
	flare_power = on_value;
	field_a90 = true;
	if (frequency != 0.0f)
		period = 1.0f / frequency;
	activate.receive(sid, uid, start_on);
}

void strobe_light_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	char value = activate.value;
	vfs_write(file, &value, 1);
	value = field_a90;
	vfs_write(file, &value, 1);
	vfs_write(file, &field_a8c, 4);
	vfs_write(file, &period, 4);
}

void strobe_light_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	char value;
	vfs_read(file, &value, 1);
	activate.value = value;
	vfs_read(file, &value, 1);
	field_a90 = value != 0;
	vfs_read(file, &field_a8c, 4);
	vfs_read(file, &period, 4);
}
