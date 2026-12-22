// Property records of actor_explo_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class actor_explo_e : public actor_model_e { public: static evalue_def_t evd_start_active, evd_explosion_type, evd_explosion_delay, evd_damage_amount, evd_damage_radius; };

static bool def_start_active = true;
static const char *enum_explosion_type[] = { "Glopp 1", (const char *)0, "Sprite Explo1", (const char *)1, "Effect 1", (const char *)2, 0 };
static float def_damage_radius = 150.0f;
static int def_explosion_type = 0;
static float def_explosion_delay = 0.0f;
static float def_damage_amount = 0.0f;

evalue_def_t actor_explo_e::evd_start_active = { actor_model_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xb1e, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_explo_e::evd_explosion_type = { &actor_explo_e::evd_start_active, "explosion_type", 0, &def_explosion_type, ET_ENUM, 0x0, sizeof(int), -1, 0xc3c, -1, -1, 0, ME_INT, (void *)enum_explosion_type };
evalue_def_t actor_explo_e::evd_explosion_delay = { &actor_explo_e::evd_explosion_type, "explosion_delay", 0, &def_explosion_delay, ET_REAL, 0x0, 4, -1, 0xc4c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t actor_explo_e::evd_damage_amount = { &actor_explo_e::evd_explosion_delay, "damage_amount", 0, &def_damage_amount, ET_REAL, 0x0, 4, -1, 0xc28, -1, -1, 0, ME_REAL, 0 };
evalue_def_t actor_explo_e::evd_damage_radius = { &actor_explo_e::evd_damage_amount, "damage_radius", 0, &def_damage_radius, ET_REAL, 0x0, 4, -1, 0xc2c, -1, -1, 0, ME_REAL, 0 };
