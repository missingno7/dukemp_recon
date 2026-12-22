// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/breakable_obstacle_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_breakable_obstacle = "breakable_obstacle";

static const float def_respawn_time = 0.0f;
static const float def_speed = 100.0f;
static const int def_damage = 10;
static const bool def_break_on_touch = false;

evalue_def_t breakable_obstacle_e::evd_manager_name = { breakable_adv_e::last_evalue_def(), "manager_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(breakable_obstacle_e, manager_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t breakable_obstacle_e::evd_break_on_touch = { &breakable_obstacle_e::evd_manager_name, "break_on_touch", 0, &def_break_on_touch, ET_BOOL, 0x0, 1, -1, offsetof(breakable_obstacle_e, break_on_touch), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_obstacle_e::evd_damage = { &breakable_obstacle_e::evd_break_on_touch, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, offsetof(breakable_obstacle_e, damage_), -1, -1, 0, ME_INT, 0 };
evalue_def_t breakable_obstacle_e::evd_sound = { &breakable_obstacle_e::evd_damage, "sound", 0, "", ET_FILE, 0x0, 64, -1, offsetof(breakable_obstacle_e, sound), -1, -1, 0, ME_STRING, (void *)".ogg|/sounds/" };
evalue_def_t breakable_obstacle_e::evd_speed = { &breakable_obstacle_e::evd_sound, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(breakable_obstacle_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t breakable_obstacle_e::evd_respawn_time = { &breakable_obstacle_e::evd_speed, "respawn_time", 0, &def_respawn_time, ET_REAL, 0x0, 4, -1, offsetof(breakable_obstacle_e, respawn_time), -1, -1, 0, ME_REAL, 0 };

breakable_obstacle_e::~breakable_obstacle_e()
{
}

void breakable_obstacle_e::init()
{
	breakable_adv_e::init();
	field_10f0 = 0;
	field_10f4 = 1;
	field_10f8 = 0;
	if (sound[0]) {
		field_10ec = snd_new(sound, 5, server);
	}
	mass.stop_matcher.reset_rules(false);
}

void breakable_obstacle_e::destroy()
{
	if (field_10ec) {
		snd_delete(field_10ec);
	}
	field_10ec = 0;
	breakable_adv_e::destroy();
}

void breakable_obstacle_e::damage(object_e *a1, float a2)
{
	breakable_adv_e::damage(a1, a2);
}

void breakable_obstacle_e::draw(const vec3_t &a1)
{
	if (!field_10e0) {
		breakable_e::draw(a1);
	}
}
