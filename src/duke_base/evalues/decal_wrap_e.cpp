// Property records of decal_wrap_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class decal_e { public: P3SHARED static evalue_def_t evd_type_class; static evalue_def_t *last_evalue_def() { return &evd_type_class; } };
class decal_wrap_e : public decal_e { public: static evalue_def_t evd_shader, evd_x_scale, evd_y_scale, evd_color, evd_alpha, evd_angle, evd_max_points, evd_wrap_type; };

static float def_x_scale = 1.0f;
static float def_alpha = 1.0f;
static uint def_max_points = 72;
static uint def_wrap_type = 1;
static vec4_t def_color(255.0f, 255.0f, 255.0f, 0.0f);
static float def_angle = 0.0f;

evalue_def_t decal_wrap_e::evd_shader = { decal_e::last_evalue_def(), "shader", 0, "", ET_SHADER, 0x0, 64, -1, 0xa5c, -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_wrap_e::evd_x_scale = { &decal_wrap_e::evd_shader, "x_scale", 0, &def_x_scale, ET_REAL, 0x0, 4, -1, 0xaac, -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_y_scale = { &decal_wrap_e::evd_x_scale, "y_scale", 0, &def_x_scale, ET_REAL, 0x0, 4, -1, 0xab0, -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_color = { &decal_wrap_e::evd_y_scale, "color", 0, &def_color, ET_COLOR, 0x0, 16, -1, 0xa9c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_wrap_e::evd_alpha = { &decal_wrap_e::evd_color, "alpha", 0, &def_alpha, ET_REAL, 0x0, 4, -1, 0xab4, -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_angle = { &decal_wrap_e::evd_alpha, "angle", 0, &def_angle, ET_REAL, 0x0, 4, -1, 0xab8, -1, -1, 0, ME_REAL, 0 };
evalue_def_t decal_wrap_e::evd_max_points = { &decal_wrap_e::evd_angle, "max_points", 0, &def_max_points, ET_U32, 0x0, 4, -1, 0xabc, -1, -1, 0, ME_U32, 0 };
evalue_def_t decal_wrap_e::evd_wrap_type = { &decal_wrap_e::evd_max_points, "wrap_type", 0, &def_wrap_type, ET_U32, 0x0, 4, -1, 0xac4, -1, -1, 0, ME_U32, 0 };
