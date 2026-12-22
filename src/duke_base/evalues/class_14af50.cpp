// Property records of class_14af50. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class world_e { public: P3SHARED static evalue_def_t evd_path; static evalue_def_t *last_evalue_def() { return &evd_path; } };
class class_14af50 : public world_e { public: static evalue_def_t evd_position; };

static vec3_t def_position(0.0f, 0.0f, 0.0f);

evalue_def_t class_14af50::evd_position = { world_e::last_evalue_def(), "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };
