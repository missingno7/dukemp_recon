// Property records of area_damage_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class area_damage_e : public class_1379c8 { public: static evalue_def_t evd_damage, evd_pulse_rate, evd_damage_type, evd_damage_target, evd_mechnuke_target; };

static const float def_damage = 10.0f;
static const float def_pulse_rate = 0.0f;
static const int def_damage_type = 0;
static const int def_damage_target = 1;
static const bool def_mechnuke_target = false;
static const char *enum_damage_type[] = { "Generic", (const char *)0, "Melee", (const char *)1, "Contact", (const char *)2, "Glopp", (const char *)3, "Glopp-Ray", (const char *)4, "Bottomless-Pit", (const char *)5, "Drowning", (const char *)6, "Electricity", (const char *)7, "Fire", (const char *)8, "Explosion", (const char *)9, 0 };
static const char *enum_damage_target[] = { "All Actors", (const char *)0, "Player/Monsters", (const char *)1, "Player only", (const char *)2, "Monsters only", (const char *)3, 0 };

evalue_def_t area_damage_e::evd_damage = { class_1379c8::last_evalue_def(), "damage", 0, &def_damage, ET_REAL, 0x0, 4, -1, 0xaf4, -1, -1, 0, ME_REAL, 0 };
evalue_def_t area_damage_e::evd_pulse_rate = { &area_damage_e::evd_damage, "pulse_rate", 0, &def_pulse_rate, ET_REAL, 0x0, 4, -1, 0xaf8, -1, -1, 0, ME_REAL, 0 };
evalue_def_t area_damage_e::evd_damage_type = { &area_damage_e::evd_pulse_rate, "damage_type", 0, &def_damage_type, ET_ENUM, 0x0, sizeof(int), -1, 0xb00, -1, -1, 0, ME_INT, (void *)enum_damage_type };
evalue_def_t area_damage_e::evd_damage_target = { &area_damage_e::evd_damage_type, "damage_target", 0, &def_damage_target, ET_ENUM, 0x0, sizeof(int), -1, 0xafc, -1, -1, 0, ME_INT, (void *)enum_damage_target };
evalue_def_t area_damage_e::evd_mechnuke_target = { &area_damage_e::evd_damage_target, "mechnuke_target", 0, &def_mechnuke_target, ET_BOOL, 0x0, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
