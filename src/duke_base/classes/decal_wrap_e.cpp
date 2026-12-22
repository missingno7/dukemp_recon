// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/decal_wrap_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static float def_x_scale = 1.0f;
static float def_alpha = 1.0f;
static uint def_max_points = 72;
static uint def_wrap_type = 1;
static vec4_t def_color(255.0f, 255.0f, 255.0f, 0.0f);
static float def_angle = 0.0f;

evalue_def_t decal_wrap_e::evd_shader = { &decal_e::evd_type_class, "shader", 0, "", ET_SHADER, 0x0, 64, -1, offsetof(decal_wrap_e, shader), -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_wrap_e::evd_x_scale = { &decal_wrap_e::evd_shader, "x_scale", 0, &def_x_scale, ET_REAL, 0x0, 4, -1, offsetof(decal_wrap_e, x_scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_y_scale = { &decal_wrap_e::evd_x_scale, "y_scale", 0, &def_x_scale, ET_REAL, 0x0, 4, -1, offsetof(decal_wrap_e, y_scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_color = { &decal_wrap_e::evd_y_scale, "color", 0, &def_color, ET_COLOR, 0x0, 16, -1, offsetof(decal_wrap_e, color), -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_wrap_e::evd_alpha = { &decal_wrap_e::evd_color, "alpha", 0, &def_alpha, ET_REAL, 0x0, 4, -1, offsetof(decal_wrap_e, alpha), -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_angle = { &decal_wrap_e::evd_alpha, "angle", 0, &def_angle, ET_REAL, 0x0, 4, -1, offsetof(decal_wrap_e, angle), -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_max_points = { &decal_wrap_e::evd_angle, "max_points", 0, &def_max_points, ET_U32, 0x0, 4, -1, offsetof(decal_wrap_e, max_points), -1, -1, 0, ME_U32, 0 };
evalue_def_t decal_wrap_e::evd_wrap_type = { &decal_wrap_e::evd_max_points, "wrap_type", 0, &def_wrap_type, ET_U32, 0x0, 4, -1, offsetof(decal_wrap_e, wrap_type), -1, -1, 0, ME_U32, 0 };

void decal_wrap_e::vf_99()
{
	field_ac0 = ((max_points * 30) + 36);
}
