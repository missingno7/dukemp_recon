// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/portal_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static vec3_t def_z_axis(0.0f, 0.0f, 1.0f);
static vec3_t def_y_axis(0.0f, 1.0f, 0.0f);
static vec3_t def_x_axis(1.0f, 0.0f, 0.0f);

evalue_def_t portal_e::evd_z_axis = { class_14af50::last_evalue_def(), "z_axis", 0, &def_z_axis, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(portal_e, z_axis), -1, -1, 0, ME_POINT, 0 };
evalue_def_t portal_e::evd_y_axis = { &portal_e::evd_z_axis, "y_axis", 0, &def_y_axis, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(portal_e, y_axis), -1, -1, 0, ME_POINT, 0 };
evalue_def_t portal_e::evd_x_axis = { &portal_e::evd_y_axis, "x_axis", 0, &def_x_axis, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(portal_e, x_axis), -1, -1, 0, ME_POINT, 0 };
evalue_def_t portal_e::evd_world_name = { &portal_e::evd_x_axis, "world_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(portal_e, world_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t portal_e::evd_portal_name = { &portal_e::evd_world_name, "portal_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(portal_e, portal_name), -1, -1, 0, ME_STRING, 0 };

portal_e::portal_e()
{
	world_name[0] = 0;
	portal_name[0] = 0;
	z_axis = def_z_axis;
	y_axis = def_y_axis;
	x_axis = def_x_axis;
	dest = 0;
	field_b28.set(0.0f, 0.0f, 0.0f);
}

void portal_e::draw(const vec3_t &camera)
{
}

void portal_e::pre_init()
{
}

void portal_e::draw_portals(const vec3_t &camera, bool mirrored)
{
}

evalue_def_t *portal_e::get_evalue_root()
{
	return &evd_portal_name;
}

const char *portal_e::get_classname()
{
	return "portal";
}

void portal_e::update_local_transforms()
{
	object_e::update_local_transforms();
}

void portal_e::retransform(axial_t *axial)
{
	axial->mult(&field_13b4.matrix, &field_13b4.inverse);
	axial->mult(&field_1374, &field_1334);
}
