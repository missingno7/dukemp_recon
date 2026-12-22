// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_waypoint_e.h"
#include "game/gen/game_module_t.h"

const char *classname_area_waypoint = "area_waypoint";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t area_waypoint_e::evd_rotation = { class_1379c8::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

area_waypoint_e::area_waypoint_e()
{
	type_user |= 0x100;
	tripped.assign(PA_output);
	tripped.set_type(PT_logical);
	tripped.value = 0;
	regp(&tripped, "tripped");
	class_138a88::vf_112();
}

area_waypoint_e::~area_waypoint_e()
{
}
