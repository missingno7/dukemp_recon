// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/obstacle_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_obstacle = "obstacle";

static const float def_speed = 100.0f;
static const int def_damage = 10;
static const int def_health = 10;

evalue_def_t obstacle_e::evd_manager_name = { model_e::last_evalue_def(), "manager_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(obstacle_e, manager_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t obstacle_e::evd_debris_name = { &obstacle_e::evd_manager_name, "debris_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(obstacle_e, debris_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t obstacle_e::evd_damage = { &obstacle_e::evd_debris_name, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, offsetof(obstacle_e, damage_), -1, -1, 0, ME_INT, 0 };
evalue_def_t obstacle_e::evd_health = { &obstacle_e::evd_damage, "health", 0, &def_health, ET_INT, 0x0, sizeof(int), -1, offsetof(obstacle_e, health), -1, -1, 0, ME_INT, 0 };
evalue_def_t obstacle_e::evd_sound = { &obstacle_e::evd_health, "sound", 0, "", ET_FILE, 0x0, 64, -1, offsetof(obstacle_e, sound), -1, -1, 0, ME_STRING, (void *)".ogg|/sounds/" };
evalue_def_t obstacle_e::evd_speed = { &obstacle_e::evd_sound, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(obstacle_e, speed), -1, -1, 0, ME_REAL, 0 };

obstacle_e::~obstacle_e()
{
}

void obstacle_e::init()
{
	model_e::init();
	draw_enabled = false;
	mass.physics = 0;
	field_15b0 = 0;
	field_15b4 = 1;
	field_15b8 = 0;
	if (sound[0]) {
		field_15ac = snd_new(sound, 5, server);
	} else {
		field_15ac = 0;
	}
	mass.stop_matcher.reset_rules(false);
}

void obstacle_e::destroy()
{
	if (field_15ac) {
		snd_delete(field_15ac);
	}
	model_e::destroy();
}
