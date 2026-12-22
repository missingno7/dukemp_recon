// Property records of actor_proj_glopp_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class actor_proj_glopp_e : public actor_model_e { public: static evalue_def_t evd_type, evd_silent, evd_replicate; };

static int def_type = 0;
static bool def_silent = false;
static int def_replicate = 0;

evalue_def_t actor_proj_glopp_e::evd_type = { actor_model_e::last_evalue_def(), "type", 0, &def_type, ET_INT, 0x0, sizeof(int), -1, 0xc54, -1, -1, 0, ME_INT, 0 };
evalue_def_t actor_proj_glopp_e::evd_silent = { &actor_proj_glopp_e::evd_type, "silent", 0, &def_silent, ET_BOOL, 0x0, 1, -1, 0xc58, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_proj_glopp_e::evd_replicate = { &actor_proj_glopp_e::evd_silent, "replicate", 0, &def_replicate, ET_INT, 0x0, sizeof(int), -1, 0xc5c, -1, -1, 0, ME_INT, 0 };
