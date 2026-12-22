// Property records of breakable_adv_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class breakable_e { public: static evalue_def_t evd_health; static evalue_def_t *last_evalue_def() { return &evd_health; } };
class breakable_adv_e : public breakable_e { public: static evalue_def_t evd_start_active, evd_debris, evd_damage_type, evd_outside_lit, evd_boss_damage; };

static const bool def_outside_lit = true;
static const bool def_boss_damage = false;
static const char *enum_damage_type[] = { "Explosive/Melee", (const char *)0, "Any", (const char *)1, 0 };
static bool def_start_active = true;
static bool def_debris = true;
static int def_damage_type = 0;

evalue_def_t breakable_adv_e::evd_start_active = { breakable_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xbe0, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_adv_e::evd_debris = { &breakable_adv_e::evd_start_active, "debris", 0, &def_debris, ET_BOOL, 0x0, 1, -1, 0xbe1, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_adv_e::evd_damage_type = { &breakable_adv_e::evd_debris, "damage_type", 0, &def_damage_type, ET_ENUM, 0x0, sizeof(int), -1, 0xbe4, -1, -1, 0, ME_INT, (void *)enum_damage_type };
evalue_def_t breakable_adv_e::evd_outside_lit = { &breakable_adv_e::evd_damage_type, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_adv_e::evd_boss_damage = { &breakable_adv_e::evd_outside_lit, "boss_damage", 0, &def_boss_damage, ET_BOOL, 0x0, 1, -1, 0xbe8, -1, -1, 0, ME_BOOL, 0 };
