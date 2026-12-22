// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/firework_spawner_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_firework_spawner = "firework_spawner";

static float def_speed = 1.0f;

evalue_def_t firework_spawner_e::evd_speed = { spawner_entity_e::last_evalue_def(), "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(firework_spawner_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t firework_spawner_e::evd_order = { &firework_spawner_e::evd_speed, "order", 0, "", ET_STRING, 0x0, 5, -1, offsetof(firework_spawner_e, order), -1, -1, 0, ME_STRING, 0 };

firework_spawner_e::firework_spawner_e()
{
	speed = def_speed;
	field_af0 = 0.0f;
	field_aec = 0;
	field_af4 = true;
}

firework_spawner_e::~firework_spawner_e()
{
}

void firework_spawner_e::init()
{
	spawner_entity_e::init();
}
