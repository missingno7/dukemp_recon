// Property records of boss_mechnukem_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class boss_mechnukem_e : public actor_model_e { public: static evalue_def_t evd_rotation, evd_final_track; };

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t boss_mechnukem_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t boss_mechnukem_e::evd_final_track = { &boss_mechnukem_e::evd_rotation, "final_track", 0, "", ET_STRING, 0x0, 4, -1, 0xb84, -1, -1, 0, ME_DSTRING, 0 };
