// Property records of spot_light_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class light_e { public: P3SHARED static evalue_def_t evd_separate_map; static evalue_def_t *last_evalue_def() { return &evd_separate_map; } };
class spot_light_e : public light_e { public: static evalue_def_t evd_rotation, evd_start_on; };

static const bool def_start_on = true;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t spot_light_e::evd_rotation = { light_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t spot_light_e::evd_start_on = { &spot_light_e::evd_rotation, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, 0xa80, -1, -1, 0, ME_BOOL, 0 };
