// Property records of mover_sub_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class mover_sub_e : public class_145ea0 { public: static evalue_def_t evd_start_point, evd_orientation, evd_rotation, evd_no_push, evd_start_running, evd_parent, evd_type, evd_play_way_sounds, evd_precede, evd_stop_sound, evd_run_sound, evd_start_sound, evd_min_dist, evd_max_dist, evd_always_collide, evd_no_grab, evd_damage, evd_damage_type, evd_when_blocked; };

static const int def_type = 1;
static const bool def_play_way_sounds = false;
static const bool def_precede = false;
static const float def_min_dist = 128.0f;
static const float def_max_dist = 512.0f;
static const int def_damage = 0;
static const int def_damage_type = 1;
static const int def_when_blocked = 2;
static const bool def_always_collide = false;
static const bool def_no_grab = false;
static const int def_orientation = 0;
static const int def_start_point = 0;
static const bool def_no_push = false;
static const bool def_start_running = true;
static const char *enum_type[] = { "Independent", (const char *)0, "Synchronized", (const char *)1, 0 };
static const char *enum_damage_type[] = { "Impact Only", (const char *)0, "Any Contact", (const char *)1, 0 };
static const char *enum_when_blocked[] = { "Kill", (const char *)0, "Reverse", (const char *)1, "Wait", (const char *)2, 0 };
static const char *enum_orientation[] = { "ignore", (const char *)0, "use way_rot", (const char *)1, "align to path", (const char *)2, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t mover_sub_e::evd_start_point = { class_145ea0::last_evalue_def(), "start_point", 0, &def_start_point, ET_INT, 0x0, sizeof(int), -1, 0xb54, -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_sub_e::evd_orientation = { &mover_sub_e::evd_start_point, "orientation", 0, &def_orientation, ET_ENUM, 0x0, sizeof(int), -1, 0xb6c, -1, -1, 0, ME_INT, (void *)enum_orientation };
evalue_def_t mover_sub_e::evd_rotation = { &mover_sub_e::evd_orientation, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t mover_sub_e::evd_no_push = { &mover_sub_e::evd_rotation, "no_push", 0, &def_no_push, ET_BOOL, 0x0, 1, -1, 0xb50, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_start_running = { &mover_sub_e::evd_no_push, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, 0xb51, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_parent = { &mover_sub_e::evd_start_running, "parent", 0, 0, ET_STRING, 0x0, 4, -1, 0xf94, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t mover_sub_e::evd_type = { &mover_sub_e::evd_parent, "type", 0, &def_type, ET_ENUM, 0x0, sizeof(int), -1, 0xf98, -1, -1, 0, ME_INT, (void *)enum_type };
evalue_def_t mover_sub_e::evd_play_way_sounds = { &mover_sub_e::evd_type, "play_way_sounds", 0, &def_play_way_sounds, ET_BOOL, 0x0, 1, -1, 0xf9c, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_precede = { &mover_sub_e::evd_play_way_sounds, "precede", 0, &def_precede, ET_BOOL, 0x0, 1, -1, 0xf9d, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_stop_sound = { &mover_sub_e::evd_precede, "stop_sound", 0, "", ET_SOUND, 0x0, 64, -1, 0xf50, -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_e::evd_run_sound = { &mover_sub_e::evd_stop_sound, "run_sound", 0, "", ET_SOUND, 0x0, 64, -1, 0xed0, -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_e::evd_start_sound = { &mover_sub_e::evd_run_sound, "start_sound", 0, "", ET_SOUND, 0x0, 64, -1, 0xf10, -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_e::evd_min_dist = { &mover_sub_e::evd_start_sound, "min_dist", 0, &def_min_dist, ET_REAL, 0x10, 4, -1, 0xebc, -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_sub_e::evd_max_dist = { &mover_sub_e::evd_min_dist, "max_dist", 0, &def_max_dist, ET_REAL, 0x10, 4, -1, 0xec0, -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_sub_e::evd_always_collide = { &mover_sub_e::evd_max_dist, "always_collide", 0, &def_always_collide, ET_BOOL, 0x0, 1, -1, 0xec4, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_no_grab = { &mover_sub_e::evd_always_collide, "no_grab", 0, &def_no_grab, ET_BOOL, 0x0, 1, -1, 0xec5, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_damage = { &mover_sub_e::evd_no_grab, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, 0xeb0, -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_sub_e::evd_damage_type = { &mover_sub_e::evd_damage, "damage_type", 0, &def_damage_type, ET_ENUM, 0x0, sizeof(int), -1, 0xeb4, -1, -1, 0, ME_INT, (void *)enum_damage_type };
evalue_def_t mover_sub_e::evd_when_blocked = { &mover_sub_e::evd_damage_type, "when_blocked", 0, &def_when_blocked, ET_ENUM, 0x0, sizeof(int), -1, 0xeb8, -1, -1, 0, ME_INT, (void *)enum_when_blocked };
