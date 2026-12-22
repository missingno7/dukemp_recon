// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/rotor_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_speed = 50.0f;
static const bool def_clockwise = true;
static const bool def_start_running = false;
static const bool def_use_vector = false;
static const int def_axis = 1;
static const float def_start_rotation = 0.0f;
static const float def_ramp_time = 0.0f;
static const bool def_stop_at_start = false;
static const char *enum_axis[] = { "X axis", (const char *)0, "Y axis", (const char *)1, "Z axis", (const char *)2, 0 };
static vec3_t def_position(0.0f, 0.0f, 0.0f);
static vec3_t def_rot_vector(0.0f, 1.0f, 0.0f);

evalue_def_t rotor_e::evd_position = { class_145ea0::last_evalue_def(), "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t rotor_e::evd_speed = { &rotor_e::evd_position, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(rotor_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t rotor_e::evd_clockwise = { &rotor_e::evd_speed, "clockwise", 0, &def_clockwise, ET_BOOL, 0x0, 1, -1, offsetof(rotor_e, clockwise), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t rotor_e::evd_start_running = { &rotor_e::evd_clockwise, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, offsetof(rotor_e, start_running), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t rotor_e::evd_use_vector = { &rotor_e::evd_start_running, "use_vector", 0, &def_use_vector, ET_BOOL, 0x0, 1, -1, offsetof(rotor_e, use_vector), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t rotor_e::evd_rot_vector = { &rotor_e::evd_use_vector, "rot_vector", 0, &def_rot_vector, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(rotor_e, rot_vector), -1, -1, 0, ME_POINT, 0 };
evalue_def_t rotor_e::evd_axis = { &rotor_e::evd_rot_vector, "axis", 0, &def_axis, ET_ENUM, 0x0, sizeof(int), -1, offsetof(rotor_e, axis), -1, -1, 0, ME_INT, (void *)enum_axis };
evalue_def_t rotor_e::evd_start_rotation = { &rotor_e::evd_axis, "start_rotation", 0, &def_start_rotation, ET_REAL, 0x0, 4, -1, offsetof(rotor_e, start_rotation), -1, -1, 0, ME_REAL, 0 };
evalue_def_t rotor_e::evd_ramp_time = { &rotor_e::evd_start_rotation, "ramp_time", 0, &def_ramp_time, ET_REAL, 0x0, 4, -1, offsetof(rotor_e, ramp_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t rotor_e::evd_stop_at_start = { &rotor_e::evd_ramp_time, "stop_at_start", 0, &def_stop_at_start, ET_BOOL, 0x0, 1, -1, offsetof(rotor_e, stop_at_start), -1, -1, 0, ME_BOOL, 0 };

rotor_e::~rotor_e()
{
}

void rotor_e::system()
{
	entity_t::system();
}
