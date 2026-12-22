// Property records of gun_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class gun_e : public actor_model_e { public: static evalue_def_t evd_gun_type; };

static const char *enum_gun_type[] = { "golden_eagle", (const char *)0, "assault_rifle", (const char *)1, "glopp_ray", (const char *)2, "pulse_cannon", (const char *)3, "rocket_launcher", (const char *)4, "shotgun", (const char *)5, 0 };
static int def_gun_type = 0;

evalue_def_t gun_e::evd_gun_type = { actor_model_e::last_evalue_def(), "gun_type", 0, &def_gun_type, ET_ENUM, 0x0, sizeof(int), -1, 0xd14, -1, -1, 0, ME_INT, (void *)enum_gun_type };
