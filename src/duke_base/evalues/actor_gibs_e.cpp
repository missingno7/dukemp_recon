// Property records of actor_gibs_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class actor_gibs_e : public actor_model_e { public: static evalue_def_t evd_start_active, evd_puss; };

static bool def_start_active = true;
static bool def_puss = false;

evalue_def_t actor_gibs_e::evd_start_active = { actor_model_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xbed, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_gibs_e::evd_puss = { &actor_gibs_e::evd_start_active, "puss", 0, &def_puss, ET_BOOL, 0x0, 1, -1, 0xf38, -1, -1, 0, ME_BOOL, 0 };
