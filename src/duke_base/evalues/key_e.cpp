// Property records of key_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class key_e : public actor_model_e { public: static evalue_def_t evd_key_type; };

static const char *enum_key_type[] = { "Key Blue", (const char *)0, "Key Yellow", (const char *)1, "Key Red", (const char *)2, 0 };
static int def_key_type = 0;

evalue_def_t key_e::evd_key_type = { actor_model_e::last_evalue_def(), "key_type", 0, &def_key_type, ET_ENUM, 0x0, sizeof(int), -1, 0xd14, -1, -1, 0, ME_INT, (void *)enum_key_type };
