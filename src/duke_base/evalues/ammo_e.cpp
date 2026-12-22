// Property records of ammo_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class ammo_e : public actor_model_e { public: static evalue_def_t evd_ammo_type; };

static const char *enum_ammo_type[] = { "Small Bullet", (const char *)0, "Large Bullet", (const char *)1, "Small C5", (const char *)2, "Large C5", (const char *)3, "Small Glopp", (const char *)4, "Large Glopp", (const char *)5, 0 };
static int def_ammo_type = 0;

evalue_def_t ammo_e::evd_ammo_type = { actor_model_e::last_evalue_def(), "ammo_type", 0, &def_ammo_type, ET_ENUM, 0x0, sizeof(int), -1, 0xd14, -1, -1, 0, ME_INT, (void *)enum_ammo_type };
