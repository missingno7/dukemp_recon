// Property records of portal_dest_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_14af50 { public: static evalue_def_t evd_position; static evalue_def_t *last_evalue_def() { return &evd_position; } };
class portal_dest_e : public class_14af50 { public: static evalue_def_t evd_rel_dest, evd_dest_rotation; };

static vec3_t def_rel_dest(0.0f, 0.0f, 32.0f);
static vec3_t def_dest_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t portal_dest_e::evd_rel_dest = { class_14af50::last_evalue_def(), "rel_dest", 0, &def_rel_dest, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xb84, -1, -1, 0, ME_POINT, 0 };
evalue_def_t portal_dest_e::evd_dest_rotation = { &portal_dest_e::evd_rel_dest, "dest_rotation", 0, &def_dest_rotation, ET_ANGLEPOINT, 0x0, sizeof(vec3_t), -1, 0xb90, -1, -1, 0, ME_POINT, 0 };
