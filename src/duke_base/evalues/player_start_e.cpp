// Property records of player_start_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class player_start_e : public object_e { public: static evalue_def_t evd_rotation; };

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t player_start_e::evd_rotation = { object_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
