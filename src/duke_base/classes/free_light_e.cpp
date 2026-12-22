// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/free_light_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const bool def_start_on = true;

evalue_def_t free_light_e::evd_start_on = { &light_e::evd_separate_map, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(free_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

free_light_e::free_light_e()
{
	regp(&activate, "activate");
	activate.value = 1;
	start_on = true;
	mass.attenuation = 6;
	mass.scale = 65535;
}

free_light_e::~free_light_e()
{
}

void free_light_e::init()
{
	light_e::init();
	activate.value = start_on;
	activate.changed = 1;
}

void free_light_e::handler()
{
	light_e::handler();
	change++;
	field_a80 = 0;
}

void free_light_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
	char v1 = activate.value;
	vfs_write(a1, &v1, 1);
}

void free_light_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	char v1;
	vfs_read(a1, &v1, 1);
	activate.value = v1;
}

void free_light_e::system()
{
	entity_t::system();
}

void free_light_e::pre_draw()
{
	if (activate.value) {
		if (rend_sphere_visible(get_world_pos(), mass.bound_radius)) {
			rend_register_light(this, 1);
		}
	}
}
