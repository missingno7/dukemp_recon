// Property records of mover_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class mover_e : public class_145ea0 { public: static evalue_def_t evd_start_point, evd_orientation, evd_rotation, evd_no_push, evd_start_running, evd_way_stop_only, evd_speed, evd_active_ramp_time, evd_way_point, evd_way_rot, evd_way_curve, evd_way_factor, evd_way_pause, evd_way_speed, evd_way_loop, evd_way_loop_on, evd_way_ramp_time, evd_movement, evd_path_type, evd_start_direction, evd_path_struct; };

static const float def_way_factor = 1.0f;
static const float def_way_pause = 0.0f;
static const int def_way_speed = -1;
static const int def_way_loop = -1;
static const bool def_way_loop_on = false;
static const float def_way_ramp_time = -1.0f;
static const float def_active_ramp_time = 0.0f;
static const int def_speed = 100;
static const int def_movement = 0;
static const int def_path_type = 0;
static const int def_orientation = 0;
static const int def_start_direction = 0;
static const int def_start_point = 0;
static const bool def_no_push = false;
static const bool def_start_running = true;
static const bool def_way_stop_only = false;
static const char *enum_movement[] = { "loop", (const char *)0, "bounce", (const char *)1, "teleport", (const char *)2, 0 };
static const char *enum_path_type[] = { "linear", (const char *)0, "bezier curve", (const char *)1, 0 };
static const char *enum_orientation[] = { "ignore", (const char *)0, "use way_rot", (const char *)1, "align to path", (const char *)2, 0 };
static const char *enum_start_direction[] = { "ascending", (const char *)0, "descending", (const char *)1, 0 };
static vec3_t def_way_point(0.0f, 0.0f, 0.0f);
static vec3_t def_way_curve(0.0f, 0.0f, 0.0f);
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static vec3_t def_way_rot(0.0f, 0.0f, 0.0f);

evalue_def_t mover_e::evd_start_point = { class_145ea0::last_evalue_def(), "start_point", 0, &def_start_point, ET_INT, 0x0, sizeof(int), -1, 0xb54, -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_e::evd_orientation = { &mover_e::evd_start_point, "orientation", 0, &def_orientation, ET_ENUM, 0x0, sizeof(int), -1, 0xb6c, -1, -1, 0, ME_INT, (void *)enum_orientation };
evalue_def_t mover_e::evd_rotation = { &mover_e::evd_orientation, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_no_push = { &mover_e::evd_rotation, "no_push", 0, &def_no_push, ET_BOOL, 0x0, 1, -1, 0xb50, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_start_running = { &mover_e::evd_no_push, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, 0xb51, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_way_stop_only = { &mover_e::evd_start_running, "way_stop_only", 0, &def_way_stop_only, ET_BOOL, 0x0, 1, -1, 0xb64, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_speed = { &mover_e::evd_way_stop_only, "speed", 0, &def_speed, ET_INT, 0x0, sizeof(int), -1, 0xb5c, -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_e::evd_active_ramp_time = { &mover_e::evd_speed, "active_ramp_time", 0, &def_active_ramp_time, ET_REAL, 0x0, 4, -1, 0xb60, -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_way_point = { &mover_e::evd_active_ramp_time, "way_point", 0, &def_way_point, ET_POINT, 0x382, sizeof(vec3_t), 8, 0xb08, -1, 0xb2c, 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_way_rot = { &mover_e::evd_way_point, "way_rot", 0, &def_way_rot, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, 0xb0c, -1, 0xb30, 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_way_curve = { &mover_e::evd_way_rot, "way_curve", 0, &def_way_curve, ET_POINT, 0x122, sizeof(vec3_t), 8, 0xb10, -1, 0xb34, 0, ME_POINT, 0 };
evalue_def_t mover_e::evd_way_factor = { &mover_e::evd_way_curve, "way_factor", 0, &def_way_factor, ET_REAL, 0x2, 4, 8, 0xb14, -1, 0xb38, 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_way_pause = { &mover_e::evd_way_factor, "way_pause", 0, &def_way_pause, ET_REAL, 0x2, 4, 8, 0xb18, -1, 0xb3c, 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_way_speed = { &mover_e::evd_way_pause, "way_speed", 0, &def_way_speed, ET_INT, 0x2, sizeof(int), 8, 0xb1c, -1, 0xb40, 0, ME_INT, 0 };
evalue_def_t mover_e::evd_way_loop = { &mover_e::evd_way_speed, "way_loop", 0, &def_way_loop, ET_INT, 0x2, sizeof(int), 8, 0xb20, -1, 0xb44, 0, ME_INT, 0 };
evalue_def_t mover_e::evd_way_loop_on = { &mover_e::evd_way_loop, "way_loop_on", 0, &def_way_loop_on, ET_BOOL, 0x2, 1, 8, 0xb24, -1, 0xb48, 0, ME_BOOL, 0 };
evalue_def_t mover_e::evd_way_ramp_time = { &mover_e::evd_way_loop_on, "way_ramp_time", 0, &def_way_ramp_time, ET_REAL, 0x2, 4, 8, 0xb28, -1, 0xb4c, 0, ME_REAL, 0 };
evalue_def_t mover_e::evd_movement = { &mover_e::evd_way_ramp_time, "movement", 0, &def_movement, ET_ENUM, 0x0, sizeof(int), -1, 0xb70, -1, -1, 0, ME_INT, (void *)enum_movement };
evalue_def_t mover_e::evd_path_type = { &mover_e::evd_movement, "path_type", 0, &def_path_type, ET_ENUM, 0x0, sizeof(int), -1, 0xb68, -1, -1, 0, ME_INT, (void *)enum_path_type };
evalue_def_t mover_e::evd_start_direction = { &mover_e::evd_path_type, "start_direction", 0, &def_start_direction, ET_ENUM, 0x0, sizeof(int), -1, 0xb58, -1, -1, 0, ME_INT, (void *)enum_start_direction };
evalue_def_t mover_e::evd_path_struct = { &mover_e::evd_start_direction, "path_struct", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"way_point way_rot way_curve way_factor way_pause way_speed way_loop way_loop_on way_ramp_time" };
