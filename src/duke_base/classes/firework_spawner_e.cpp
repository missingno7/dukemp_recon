// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_system.h"
#include "game/gen/firework_spawner_e.h"
#include "game/gen/game_module_t.h"
#include <stdlib.h>
#include <stddef.h>

const char *classname_firework_spawner = "firework_spawner";

static float def_speed = 1.0f;

evalue_def_t firework_spawner_e::evd_speed = { spawner_entity_e::last_evalue_def(), "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(firework_spawner_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t firework_spawner_e::evd_order = { &firework_spawner_e::evd_speed, "order", 0, "", ET_STRING, 0x0, 5, -1, offsetof(firework_spawner_e, order), -1, -1, 0, ME_STRING, 0 };

firework_spawner_e::firework_spawner_e()
{
	speed = def_speed;
	last_time = 0.0f;
	order_index = 0;
	enabled = true;
}

firework_spawner_e::~firework_spawner_e()
{
}

void firework_spawner_e::init()
{
	spawner_entity_e::init();
}

void firework_spawner_e::handler()
{
	if (enabled && (float)server->loc_time - last_time > (double)speed)
		fire();
}

// Every digit of the order stands for a direction.
void firework_spawner_e::fire()
{
	last_time = server->loc_time;
	char digit[1];
	v_strncpy(digit, &order[order_index], 1);
	int n = atoi(digit);
	order_index++;
	if (order_index > 3)
		order_index = 0;
	if (n < 1)
		n = 1;
	else if (n > 4)
		n = 4;
	switch (n) {
	case 1:
		spawn_dir.set(-250.0f, 1500.0f, -250.0f);
		break;
	case 2:
		spawn_dir.set(-250.0f, 1100.0f, -250.0f);
		break;
	case 3:
		spawn_dir.set(250.0f, 1500.0f, 250.0f);
		break;
	case 4:
		spawn_dir.set(250.0f, 1100.0f, 250.0f);
		break;
	}
	sub_b5f70();
}
