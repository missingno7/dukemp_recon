// Property records of rope_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class rope_e : public object_e { public: static evalue_def_t evd_target, evd_target_offset, evd_shader, evd_width, evd_lock_type, evd_curve, evd_curve_target, evd_resolution; };

static const char *def_shader = "shaders/e01/rope.shd";
static const char *enum_lock_type[] = { "Lock at target", (const char *)0, "Lock here", (const char *)1, "Lock both", (const char *)2, 0 };
static int def_resolution = 1;
static float def_width = 3.0f;
static vec3_t def_target_offset(0.0f, 0.0f, 0.0f);
static vec3_t def_curve(0.0f, 0.0f, 0.0f);
static vec3_t def_curve_target(0.0f, 0.0f, 0.0f);
static int def_lock_type = 0;

evalue_def_t rope_e::evd_target = { object_e::last_evalue_def(), "target", 0, "", ET_STRING, 0x0, 32, -1, 0xa18, -1, -1, 0, ME_STRING, 0 };
evalue_def_t rope_e::evd_target_offset = { &rope_e::evd_target, "target_offset", 0, &def_target_offset, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xa38, -1, -1, 0, ME_POINT, 0 };
evalue_def_t rope_e::evd_shader = { &rope_e::evd_target_offset, "shader", 0, def_shader, ET_SKIN, 0x0, 64, -1, 0xa44, -1, -1, 0, ME_STRING, 0 };
evalue_def_t rope_e::evd_width = { &rope_e::evd_shader, "width", 0, &def_width, ET_REAL, 0x0, 4, -1, 0xa84, -1, -1, 0, ME_REAL, 0 };
evalue_def_t rope_e::evd_lock_type = { &rope_e::evd_width, "lock_type", 0, &def_lock_type, ET_ENUM, 0x0, sizeof(int), -1, 0xa14, -1, -1, 0, ME_INT, (void *)enum_lock_type };
evalue_def_t rope_e::evd_curve = { &rope_e::evd_lock_type, "curve", 0, &def_curve, ET_POINT, 0x20, sizeof(vec3_t), -1, 0xa88, -1, -1, 0, ME_POINT, 0 };
evalue_def_t rope_e::evd_curve_target = { &rope_e::evd_curve, "curve_target", 0, &def_curve_target, ET_POINT, 0x20, sizeof(vec3_t), -1, 0xa94, -1, -1, 0, ME_POINT, 0 };
evalue_def_t rope_e::evd_resolution = { &rope_e::evd_curve_target, "resolution", 0, &def_resolution, ET_INT, 0x0, sizeof(int), -1, 0xaa0, -1, -1, 0, ME_INT, 0 };
