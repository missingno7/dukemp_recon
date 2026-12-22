// Property records of pendulum_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class pendulum_e : public class_145ea0 { public: static evalue_def_t evd_direction, evd_speed, evd_start_running, evd_max_angle, evd_collision; };

static const int def_direction = 0;
static const float def_speed = 50.0f;
static const bool def_start_running = false;
static const float def_max_angle = 0.0f;
static const bool def_collision = false;
static const char *enum_direction[] = { "around X", (const char *)0, "around Y", (const char *)1, "around Z", (const char *)2, 0 };

evalue_def_t pendulum_e::evd_direction = { class_145ea0::last_evalue_def(), "direction", 0, &def_direction, ET_ENUM, 0x0, sizeof(int), -1, 0xb14, -1, -1, 0, ME_INT, (void *)enum_direction };
evalue_def_t pendulum_e::evd_speed = { &pendulum_e::evd_direction, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, 0xb0c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t pendulum_e::evd_start_running = { &pendulum_e::evd_speed, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, 0xb08, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t pendulum_e::evd_max_angle = { &pendulum_e::evd_start_running, "max_angle", 0, &def_max_angle, ET_REAL, 0x0, 4, -1, 0xb10, -1, -1, 0, ME_REAL, 0 };
evalue_def_t pendulum_e::evd_collision = { &pendulum_e::evd_max_angle, "collision", 0, &def_collision, ET_BOOL, 0x0, 1, -1, 0xb18, -1, -1, 0, ME_BOOL, 0 };
