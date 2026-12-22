// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/pendulum_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_direction = 0;
static const float def_speed = 50.0f;
static const bool def_start_running = false;
static const float def_max_angle = 0.0f;
static const bool def_collision = false;
static const char *enum_direction[] = { "around X", (const char *)0, "around Y", (const char *)1, "around Z", (const char *)2, 0 };

evalue_def_t pendulum_e::evd_direction = { class_145ea0::last_evalue_def(), "direction", 0, &def_direction, ET_ENUM, 0x0, sizeof(int), -1, offsetof(pendulum_e, direction), -1, -1, 0, ME_INT, (void *)enum_direction };
evalue_def_t pendulum_e::evd_speed = { &pendulum_e::evd_direction, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(pendulum_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t pendulum_e::evd_start_running = { &pendulum_e::evd_speed, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, offsetof(pendulum_e, start_running), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t pendulum_e::evd_max_angle = { &pendulum_e::evd_start_running, "max_angle", 0, &def_max_angle, ET_REAL, 0x0, 4, -1, offsetof(pendulum_e, max_angle), -1, -1, 0, ME_REAL, 0 };
evalue_def_t pendulum_e::evd_collision = { &pendulum_e::evd_max_angle, "collision", 0, &def_collision, ET_BOOL, 0x0, 1, -1, offsetof(pendulum_e, collision), -1, -1, 0, ME_BOOL, 0 };

void pendulum_e::system()
{
	entity_t::system();
}

pendulum_e::~pendulum_e()
{
}
