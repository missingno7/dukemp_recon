// Property records of mover_adv_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class mover_e { public: static evalue_def_t evd_path_struct; static evalue_def_t *last_evalue_def() { return &evd_path_struct; } };
class mover_adv_e : public mover_e { public: static evalue_def_t evd_stop_sound, evd_run_sound, evd_start_sound, evd_min_dist, evd_max_dist, evd_always_collide, evd_no_grab, evd_damage, evd_damage_type, evd_when_blocked, evd_way_sound, evd_path_struct; };

static const int def_damage = 0;
static const int def_damage_type = 1;
static const int def_when_blocked = 2;
static const float def_min_dist = 128.0f;
static const float def_max_dist = 512.0f;
static const bool def_always_collide = false;
static const bool def_no_grab = false;
static const char *enum_damage_type[] = { "Pushing Contact", (const char *)0, "Any Contact", (const char *)1, 0 };
static const char *enum_when_blocked[] = { "Kill", (const char *)0, "Reverse", (const char *)1, "Wait", (const char *)2, 0 };

evalue_def_t mover_adv_e::evd_stop_sound = { mover_e::last_evalue_def(), "stop_sound", 0, "", ET_SOUND, 0x0, 64, -1, 0xf50, -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_adv_e::evd_run_sound = { &mover_adv_e::evd_stop_sound, "run_sound", 0, "", ET_SOUND, 0x0, 64, -1, 0xed0, -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_adv_e::evd_start_sound = { &mover_adv_e::evd_run_sound, "start_sound", 0, "", ET_SOUND, 0x0, 64, -1, 0xf10, -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_adv_e::evd_min_dist = { &mover_adv_e::evd_start_sound, "min_dist", 0, &def_min_dist, ET_REAL, 0x10, 4, -1, 0xebc, -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_adv_e::evd_max_dist = { &mover_adv_e::evd_min_dist, "max_dist", 0, &def_max_dist, ET_REAL, 0x10, 4, -1, 0xec0, -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_adv_e::evd_always_collide = { &mover_adv_e::evd_max_dist, "always_collide", 0, &def_always_collide, ET_BOOL, 0x0, 1, -1, 0xec4, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_adv_e::evd_no_grab = { &mover_adv_e::evd_always_collide, "no_grab", 0, &def_no_grab, ET_BOOL, 0x0, 1, -1, 0xec5, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_adv_e::evd_damage = { &mover_adv_e::evd_no_grab, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, 0xeb0, -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_adv_e::evd_damage_type = { &mover_adv_e::evd_damage, "damage_type", 0, &def_damage_type, ET_ENUM, 0x0, sizeof(int), -1, 0xeb4, -1, -1, 0, ME_INT, (void *)enum_damage_type };
evalue_def_t mover_adv_e::evd_when_blocked = { &mover_adv_e::evd_damage_type, "when_blocked", 0, &def_when_blocked, ET_ENUM, 0x0, sizeof(int), -1, 0xeb8, -1, -1, 0, ME_INT, (void *)enum_when_blocked };
evalue_def_t mover_adv_e::evd_way_sound = { &mover_adv_e::evd_when_blocked, "way_sound", 0, "", ET_SOUND, 0x2, 64, 8, 0xec8, -1, 0xecc, 0, ME_STRING, 0 };
evalue_def_t mover_adv_e::evd_path_struct = { &mover_adv_e::evd_way_sound, "path_struct", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"way_point way_rot way_curve way_factor way_pause way_speed way_loop way_loop_on way_ramp_time way_sound" };
