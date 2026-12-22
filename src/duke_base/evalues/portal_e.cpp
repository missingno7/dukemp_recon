// Property records of portal_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_14af50 { public: static evalue_def_t evd_position; static evalue_def_t *last_evalue_def() { return &evd_position; } };
class portal_e : public class_14af50 { public: static evalue_def_t evd_z_axis, evd_y_axis, evd_x_axis, evd_world_name, evd_portal_name; };

static vec3_t def_z_axis(0.0f, 0.0f, 1.0f);
static vec3_t def_x_axis(1.0f, 0.0f, 0.0f);
static vec3_t def_y_axis(0.0f, 1.0f, 0.0f);

evalue_def_t portal_e::evd_z_axis = { class_14af50::last_evalue_def(), "z_axis", 0, &def_z_axis, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xb1c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t portal_e::evd_y_axis = { &portal_e::evd_z_axis, "y_axis", 0, &def_y_axis, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xb10, -1, -1, 0, ME_POINT, 0 };
evalue_def_t portal_e::evd_x_axis = { &portal_e::evd_y_axis, "x_axis", 0, &def_x_axis, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xb04, -1, -1, 0, ME_POINT, 0 };
evalue_def_t portal_e::evd_world_name = { &portal_e::evd_x_axis, "world_name", 0, "", ET_STRING, 0x0, 1024, -1, 0xb34, -1, -1, 0, ME_STRING, 0 };
evalue_def_t portal_e::evd_portal_name = { &portal_e::evd_world_name, "portal_name", 0, "", ET_STRING, 0x0, 1024, -1, 0xf34, -1, -1, 0, ME_STRING, 0 };
