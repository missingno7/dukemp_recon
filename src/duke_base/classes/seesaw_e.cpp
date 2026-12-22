// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/seesaw_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_seesaw = "seesaw";

static const float def_cycle_time = 1.0f;
static const int def_rot_type = 1;
static const bool def_start_active = true;
static const bool def_outside_lit = true;
static const char *enum_rot_type[] = { "Linear", (const char *)0, "Smooth", (const char *)1, 0 };
static vec3_t def_rot_begin(0.0f, 0.0f, 0.0f);
static vec3_t def_rot_end(0.0f, 0.0f, 0.0f);

evalue_def_t seesaw_e::evd_rot_begin = { class_145ea0::last_evalue_def(), "rot_begin", 0, &def_rot_begin, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(seesaw_e, rot_begin), -1, -1, 0, ME_POINT, 0 };
evalue_def_t seesaw_e::evd_rot_end = { &seesaw_e::evd_rot_begin, "rot_end", 0, &def_rot_end, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(seesaw_e, rot_end), -1, -1, 0, ME_POINT, 0 };
evalue_def_t seesaw_e::evd_cycle_time = { &seesaw_e::evd_rot_end, "cycle_time", 0, &def_cycle_time, ET_REAL, 0x0, 4, -1, offsetof(seesaw_e, cycle_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t seesaw_e::evd_rot_type = { &seesaw_e::evd_cycle_time, "rot_type", 0, &def_rot_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(seesaw_e, rot_type), -1, -1, 0, ME_INT, (void *)enum_rot_type };
evalue_def_t seesaw_e::evd_start_active = { &seesaw_e::evd_rot_type, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(seesaw_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t seesaw_e::evd_outside_lit = { &seesaw_e::evd_start_active, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(seesaw_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

seesaw_e::~seesaw_e()
{
}

void seesaw_e::pre_destroy()
{
	object_e::pre_destroy();
}

void seesaw_e::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	mass.axial.rotate(mass.c_rotation);
}
