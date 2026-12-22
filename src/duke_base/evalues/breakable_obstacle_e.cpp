// Property records of breakable_obstacle_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class breakable_adv_e { public: static evalue_def_t evd_boss_damage; static evalue_def_t *last_evalue_def() { return &evd_boss_damage; } };
class breakable_obstacle_e : public breakable_adv_e { public: static evalue_def_t evd_manager_name, evd_break_on_touch, evd_damage, evd_sound, evd_speed, evd_respawn_time; };

static const float def_respawn_time = 0.0f;
static const float def_speed = 100.0f;
static const int def_damage = 10;
static const bool def_break_on_touch = false;

evalue_def_t breakable_obstacle_e::evd_manager_name = { breakable_adv_e::last_evalue_def(), "manager_name", 0, "", ET_STRING, 0x0, 1024, -1, 0xc8c, -1, -1, 0, ME_STRING, 0 };
evalue_def_t breakable_obstacle_e::evd_break_on_touch = { &breakable_obstacle_e::evd_manager_name, "break_on_touch", 0, &def_break_on_touch, ET_BOOL, 0x0, 1, -1, 0x108c, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_obstacle_e::evd_damage = { &breakable_obstacle_e::evd_break_on_touch, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, 0x10d4, -1, -1, 0, ME_INT, 0 };
evalue_def_t breakable_obstacle_e::evd_sound = { &breakable_obstacle_e::evd_damage, "sound", 0, "", ET_FILE, 0x0, 64, -1, 0x1094, -1, -1, 0, ME_STRING, (void *)".ogg|/sounds/" };
evalue_def_t breakable_obstacle_e::evd_speed = { &breakable_obstacle_e::evd_sound, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, 0x1090, -1, -1, 0, ME_REAL, 0 };
evalue_def_t breakable_obstacle_e::evd_respawn_time = { &breakable_obstacle_e::evd_speed, "respawn_time", 0, &def_respawn_time, ET_REAL, 0x0, 4, -1, 0x10d8, -1, -1, 0, ME_REAL, 0 };
