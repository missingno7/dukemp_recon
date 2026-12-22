// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/warn_light_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_speed = 90.0f;
static const bool def_clockwise = true;
static const bool def_start_on = true;
static const int def_cone_type = 1;
static const int def_rot_axis = 1;
static const char *enum_cone_type[] = { "single cone", (const char *)0, "dual cone", (const char *)1, 0 };
static const char *enum_rot_axis[] = { "X", (const char *)0, "Y", (const char *)1, "Z", (const char *)2, 0 };

evalue_def_t warn_light_e::evd_speed = { &light_e::evd_separate_map, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(warn_light_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t warn_light_e::evd_clockwise = { &warn_light_e::evd_speed, "clockwise", 0, &def_clockwise, ET_BOOL, 0x0, 1, -1, offsetof(warn_light_e, clockwise), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t warn_light_e::evd_start_on = { &warn_light_e::evd_clockwise, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(warn_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t warn_light_e::evd_cone_type = { &warn_light_e::evd_start_on, "cone_type", 0, &def_cone_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(warn_light_e, cone_type), -1, -1, 0, ME_INT, (void *)enum_cone_type };
evalue_def_t warn_light_e::evd_rot_axis = { &warn_light_e::evd_cone_type, "rot_axis", 0, &def_rot_axis, ET_ENUM, 0x0, sizeof(int), -1, offsetof(warn_light_e, rot_axis), -1, -1, 0, ME_INT, (void *)enum_rot_axis };

warn_light_e::warn_light_e()
{
	speed = def_speed;
	clockwise = true;
	mass.separate_map = 1;
	field_a94 = 0;
	start_on = true;
	regp(&activate, "activate");
	activate.assign(PA_input);
	cone_type = 1;
	rot_axis = 1;
}

warn_light_e::~warn_light_e()
{
}

void warn_light_e::pre_draw()
{
	if (activate.value) {
		if (rend_sphere_visible(get_world_pos(), mass.bound_radius)) {
			rend_register_light(this, 0);
		}
	}
}

void warn_light_e::system()
{
	entity_t::system();
}
