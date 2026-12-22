// Property records of ego_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class ego_e : public actor_model_e { public: static evalue_def_t evd_health_type; };

static const char *enum_health_type[] = { "Small Health", (const char *)0, "Large Health", (const char *)1, 0 };
static int def_health_type = 0;

evalue_def_t ego_e::evd_health_type = { actor_model_e::last_evalue_def(), "health_type", 0, &def_health_type, ET_ENUM, 0x0, sizeof(int), -1, 0xd14, -1, -1, 0, ME_INT, (void *)enum_health_type };
