// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/portal_dest_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static vec3_t def_rel_dest(0.0f, 0.0f, 32.0f);
static vec3_t def_dest_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t portal_dest_e::evd_rel_dest = { class_14af50::last_evalue_def(), "rel_dest", 0, &def_rel_dest, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(portal_dest_e, rel_dest), -1, -1, 0, ME_POINT, 0 };
evalue_def_t portal_dest_e::evd_dest_rotation = { &portal_dest_e::evd_rel_dest, "dest_rotation", 0, &def_dest_rotation, ET_ANGLEPOINT, 0x0, sizeof(vec3_t), -1, offsetof(portal_dest_e, dest_rotation), -1, -1, 0, ME_POINT, 0 };

portal_dest_e::portal_dest_e()
{
	rel_dest = def_rel_dest;
	dest_rotation = def_dest_rotation;
	unk_a78 = false;
	type &= ~0x100;
	field_b04.unify();
}

evalue_def_t *portal_dest_e::get_evalue_root()
{
	return &evd_dest_rotation;
}

const char *portal_dest_e::get_classname()
{
	return "portal_dest";
}

void portal_dest_e::retransform(axial_t *axial)
{
	axial->mult(&field_b04.matrix, &field_b04.inverse);
	axial->mult(&mass.axial.inverse, &mass.axial.matrix);
}

void portal_dest_e::pre_init()
{
	object_e::pre_init();
}
