// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/controlled_light_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const bool def_start_on = true;

evalue_def_t controlled_light_e::evd_start_on = { &light_e::evd_separate_map, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(controlled_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

controlled_light_e::controlled_light_e()
{
	regp(&activate, "activate");
	regp(&power, "power");
	power.value = 65535;
	start_on = true;
	mass.separate_map = 1;
}

controlled_light_e::~controlled_light_e()
{
}

void controlled_light_e::handler()
{
	light_e::handler();
	if (activate.changed) {
		if (activate.value) {
			mass.scale = 65535;
			change++;
		} else {
			mass.scale = 0;
			change++;
		}
		activate.reset();
	}
	if (power.changed) {
		mass.scale = power.value;
		change++;
		power.reset();
	}
	flare_power = mass.scale * (1.0f / 65535.0f);
}

evalue_def_t *controlled_light_e::get_evalue_root()
{
	return &evd_start_on;
}

const char *controlled_light_e::get_classname()
{
	return "controlled_light";
}

void controlled_light_e::init()
{
	light_e::init();
	if (start_on) {
		activate.value = 1;
		power.value = 65535;
		mass.scale = 65535;
		activate.set();
	} else {
		activate.value = 0;
		power.value = 0;
		mass.scale = 0;
		activate.set();
	}
}

void controlled_light_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	char value = activate.value;
	vfs_write(file, &value, 1);
	vfs_write(file, &power.value, 4);
}

void controlled_light_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	char value;
	vfs_read(file, &value, 1);
	activate.value = value;
	vfs_read(file, &power.value, 4);
}

void controlled_light_e::system()
{
	entity_t::system();
}
