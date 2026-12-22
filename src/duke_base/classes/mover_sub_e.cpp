// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/mover_sub_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_mover_sub = "mover_sub";

class class_178ab0 { public: static evalue_def_t evd_start_running; static evalue_def_t *last_evalue_def() { return &evd_start_running; } };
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
static const char *enum_type[] = { "Independent", (const char *)0, "Synchronized", (const char *)1, 0 };
static const char *enum_damage_type[] = { "Impact Only", (const char *)0, "Any Contact", (const char *)1, 0 };
static const char *enum_when_blocked[] = { "Kill", (const char *)0, "Reverse", (const char *)1, "Wait", (const char *)2, 0 };

evalue_def_t mover_sub_e::evd_parent = { &class_178ab0::evd_start_running, "parent", 0, 0, ET_STRING, 0x0, 4, -1, offsetof(mover_sub_e, parent), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t mover_sub_e::evd_type = { &mover_sub_e::evd_parent, "type", 0, &def_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_sub_e, type), -1, -1, 0, ME_INT, (void *)enum_type };
evalue_def_t mover_sub_e::evd_play_way_sounds = { &mover_sub_e::evd_type, "play_way_sounds", 0, &def_play_way_sounds, ET_BOOL, 0x0, 1, -1, offsetof(mover_sub_e, play_way_sounds), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_precede = { &mover_sub_e::evd_play_way_sounds, "precede", 0, &def_precede, ET_BOOL, 0x0, 1, -1, offsetof(mover_sub_e, precede), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_stop_sound = { &mover_sub_e::evd_precede, "stop_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_e, stop_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_e::evd_run_sound = { &mover_sub_e::evd_stop_sound, "run_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_e, run_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_e::evd_start_sound = { &mover_sub_e::evd_run_sound, "start_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_e, start_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_e::evd_min_dist = { &mover_sub_e::evd_start_sound, "min_dist", 0, &def_min_dist, ET_REAL, 0x10, 4, -1, offsetof(mover_sub_e, min_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_sub_e::evd_max_dist = { &mover_sub_e::evd_min_dist, "max_dist", 0, &def_max_dist, ET_REAL, 0x10, 4, -1, offsetof(mover_sub_e, max_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_sub_e::evd_always_collide = { &mover_sub_e::evd_max_dist, "always_collide", 0, &def_always_collide, ET_BOOL, 0x0, 1, -1, offsetof(mover_sub_e, always_collide), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_no_grab = { &mover_sub_e::evd_always_collide, "no_grab", 0, &def_no_grab, ET_BOOL, 0x0, 1, -1, offsetof(mover_sub_e, no_grab), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_damage = { &mover_sub_e::evd_no_grab, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_sub_e, damage_), -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_sub_e::evd_damage_type = { &mover_sub_e::evd_damage, "damage_type", 0, &def_damage_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_sub_e, damage_type), -1, -1, 0, ME_INT, (void *)enum_damage_type };
evalue_def_t mover_sub_e::evd_when_blocked = { &mover_sub_e::evd_damage_type, "when_blocked", 0, &def_when_blocked, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_sub_e, when_blocked), -1, -1, 0, ME_INT, (void *)enum_when_blocked };

mover_sub_e::mover_sub_e()
{
	type_user |= 16;
	parent.set("");
	play_way_sounds = false;
	precede = false;
	always_collide = false;
	no_grab = false;
	field_fa0 = 0;
	field_fa4 = false;
	field_fa5 = false;
	field_fa6 = false;
	type = 1;
}

mover_sub_e::~mover_sub_e()
{
}

void mover_sub_e::draw(const vec3_t &a1)
{
	if (!field_fa6) {
		mover_adv_e::draw(a1);
	}
}

void mover_sub_e::store_user_state(void *a1)
{
	int v1 = 1;
	mover_e::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_fa0, 4);
	vfs_write(a1, &field_fa4, 1);
	vfs_write(a1, &field_fa5, 1);
	vfs_write(a1, &field_fa6, 1);
}

void mover_sub_e::restore_user_state(void *a1)
{
	mover_e::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_fa0, 4);
	vfs_read(a1, &field_fa4, 1);
	vfs_read(a1, &field_fa5, 1);
	vfs_read(a1, &field_fa6, 1);
}
