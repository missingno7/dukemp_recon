// Property records of sprite_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class sprite_e : public object_e { public: static evalue_def_t evd_position, evd_shader, evd_x_scale, evd_y_scale; };

static const float def_x_scale = 1.0f;
static const float def_y_scale = 1.0f;
static vec3_t def_position(0.0f, 0.0f, 0.0f);

evalue_def_t sprite_e::evd_position = { object_e::last_evalue_def(), "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t sprite_e::evd_shader = { &sprite_e::evd_position, "shader", 0, "", ET_SHADER, 0x0, 64, -1, 0xa14, -1, -1, 0, ME_STRING, 0 };
evalue_def_t sprite_e::evd_x_scale = { &sprite_e::evd_shader, "x_scale", 0, &def_x_scale, ET_REAL, 0x0, 4, -1, 0xa54, -1, -1, 0, ME_REAL, 0 };
evalue_def_t sprite_e::evd_y_scale = { &sprite_e::evd_x_scale, "y_scale", 0, &def_y_scale, ET_REAL, 0x0, 4, -1, 0xa58, -1, -1, 0, ME_REAL, 0 };
