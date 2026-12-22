// Property records of mover_curve_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class mover_curve_e : public class_145ea0 { public: static evalue_def_t evd_start_running, evd_stop_at_point, evd_speed, evd_loop_type, evd_way_point, evd_way_rot, evd_way_curve, evd_way_factor, evd_way_path; };

static const float def_way_factor = 1.0f;
static const float def_speed = 1.4e-43f;
static const int def_loop_type = 0;
static const bool def_start_running = true;
static const bool def_stop_at_point = false;
static const char *enum_loop_type[] = { "loop", (const char *)0, "bounce", (const char *)1, "once", (const char *)2, 0 };
static vec3_t def_way_point(0.0f, 0.0f, 0.0f);
static vec3_t def_way_curve(0.0f, 0.0f, 0.0f);
static vec3_t def_way_rot(0.0f, 0.0f, 0.0f);

evalue_def_t mover_curve_e::evd_start_running = { class_145ea0::last_evalue_def(), "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, 0xb28, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_curve_e::evd_stop_at_point = { &mover_curve_e::evd_start_running, "stop_at_point", 0, &def_stop_at_point, ET_BOOL, 0x0, 1, -1, 0xb29, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_curve_e::evd_speed = { &mover_curve_e::evd_stop_at_point, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, 0xb2c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_curve_e::evd_loop_type = { &mover_curve_e::evd_speed, "loop_type", 0, &def_loop_type, ET_ENUM, 0x0, sizeof(int), -1, 0xb30, -1, -1, 0, ME_INT, (void *)enum_loop_type };
evalue_def_t mover_curve_e::evd_way_point = { &mover_curve_e::evd_loop_type, "way_point", 0, &def_way_point, ET_POINT, 0xb82, sizeof(vec3_t), 8, 0xb08, -1, 0xb18, 0, ME_POINT, 0 };
evalue_def_t mover_curve_e::evd_way_rot = { &mover_curve_e::evd_way_point, "way_rot", 0, &def_way_rot, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, 0xb0c, -1, 0xb1c, 0, ME_POINT, 0 };
evalue_def_t mover_curve_e::evd_way_curve = { &mover_curve_e::evd_way_rot, "way_curve", 0, &def_way_curve, ET_POINT, 0x922, sizeof(vec3_t), 8, 0xb10, -1, 0xb20, 0, ME_POINT, 0 };
evalue_def_t mover_curve_e::evd_way_factor = { &mover_curve_e::evd_way_curve, "way_factor", 0, &def_way_factor, ET_REAL, 0x102, 4, 8, 0xb14, -1, 0xb24, 0, ME_REAL, 0 };
evalue_def_t mover_curve_e::evd_way_path = { &mover_curve_e::evd_way_factor, "way_path", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"way_point way_rot way_curve way_factor" };
