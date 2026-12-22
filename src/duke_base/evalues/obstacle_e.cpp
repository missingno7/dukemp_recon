// Property records of obstacle_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class model_e { public: static evalue_def_t evd_alt_skins; static evalue_def_t *last_evalue_def() { return &evd_alt_skins; } };
class obstacle_e : public model_e { public: static evalue_def_t evd_manager_name, evd_debris_name, evd_damage, evd_health, evd_sound, evd_speed; };

static const float def_speed = 100.0f;
static const int def_damage = 10;
static const int def_health = 10;

evalue_def_t obstacle_e::evd_manager_name = { model_e::last_evalue_def(), "manager_name", 0, "", ET_STRING, 0x0, 1024, -1, 0xd58, -1, -1, 0, ME_STRING, 0 };
evalue_def_t obstacle_e::evd_debris_name = { &obstacle_e::evd_manager_name, "debris_name", 0, "", ET_STRING, 0x0, 1024, -1, 0x1158, -1, -1, 0, ME_STRING, 0 };
evalue_def_t obstacle_e::evd_damage = { &obstacle_e::evd_debris_name, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, 0x159c, -1, -1, 0, ME_INT, 0 };
evalue_def_t obstacle_e::evd_health = { &obstacle_e::evd_damage, "health", 0, &def_health, ET_INT, 0x0, sizeof(int), -1, 0x15a0, -1, -1, 0, ME_INT, 0 };
evalue_def_t obstacle_e::evd_sound = { &obstacle_e::evd_health, "sound", 0, "", ET_FILE, 0x0, 64, -1, 0x155c, -1, -1, 0, ME_STRING, (void *)".ogg|/sounds/" };
evalue_def_t obstacle_e::evd_speed = { &obstacle_e::evd_sound, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, 0x1558, -1, -1, 0, ME_REAL, 0 };
