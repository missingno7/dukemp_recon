// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/rope_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_rope = "rope";

static const char *def_shader = "shaders/e01/rope.shd";
static const char *enum_lock_type[] = { "Lock at target", (const char *)0, "Lock here", (const char *)1, "Lock both", (const char *)2, 0 };
static int def_resolution = 1;
static float def_width = 3.0f;
static vec3_t def_target_offset(0.0f, 0.0f, 0.0f);
static vec3_t def_curve(0.0f, 0.0f, 0.0f);
static vec3_t def_curve_target(0.0f, 0.0f, 0.0f);
static int def_lock_type = 0;

evalue_def_t rope_e::evd_target = { &object_e::evd_useable, "target", 0, "", ET_STRING, 0x0, 32, -1, offsetof(rope_e, target), -1, -1, 0, ME_STRING, 0 };
evalue_def_t rope_e::evd_target_offset = { &rope_e::evd_target, "target_offset", 0, &def_target_offset, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(rope_e, target_offset), -1, -1, 0, ME_POINT, 0 };
evalue_def_t rope_e::evd_shader = { &rope_e::evd_target_offset, "shader", 0, def_shader, ET_SKIN, 0x0, 64, -1, offsetof(rope_e, shader), -1, -1, 0, ME_STRING, 0 };
evalue_def_t rope_e::evd_width = { &rope_e::evd_shader, "width", 0, &def_width, ET_REAL, 0x0, 4, -1, offsetof(rope_e, width), -1, -1, 0, ME_REAL, 0 };
evalue_def_t rope_e::evd_lock_type = { &rope_e::evd_width, "lock_type", 0, &def_lock_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(rope_e, lock_type), -1, -1, 0, ME_INT, (void *)enum_lock_type };
evalue_def_t rope_e::evd_curve = { &rope_e::evd_lock_type, "curve", 0, &def_curve, ET_POINT, 0x20, sizeof(vec3_t), -1, offsetof(rope_e, curve), -1, -1, 0, ME_POINT, 0 };
evalue_def_t rope_e::evd_curve_target = { &rope_e::evd_curve, "curve_target", 0, &def_curve_target, ET_POINT, 0x20, sizeof(vec3_t), -1, offsetof(rope_e, curve_target), -1, -1, 0, ME_POINT, 0 };
evalue_def_t rope_e::evd_resolution = { &rope_e::evd_curve_target, "resolution", 0, &def_resolution, ET_INT, 0x0, sizeof(int), -1, offsetof(rope_e, resolution), -1, -1, 0, ME_INT, 0 };

rope_e::~rope_e()
{
}
