// Property records of gen_sprite_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class gen_sprite_e : public object_e { public: static evalue_def_t evd_position, evd_shader, evd_x_size, evd_y_size, evd_x_tile, evd_y_tile, evd_sprite_type; };

static const int def_x_size = 128;
static const int def_y_size = 128;
static const float def_x_tile = 1.0f;
static const float def_y_tile = 1.0f;
static const int def_sprite_type = 1;
static const char *enum_sprite_type[] = { "pivot rnd x-axis", (const char *)0, "pivot rnd y-axis", (const char *)1, "pivot rnd z-axis", (const char *)2, "pivot rnd all axes", (const char *)3, "x sprite", (const char *)4, 0 };
static vec3_t def_position(0.0f, 0.0f, 0.0f);

evalue_def_t gen_sprite_e::evd_position = { object_e::last_evalue_def(), "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t gen_sprite_e::evd_shader = { &gen_sprite_e::evd_position, "shader", 0, "", ET_SHADER, 0x0, 64, -1, 0xa14, -1, -1, 0, ME_STRING, 0 };
evalue_def_t gen_sprite_e::evd_x_size = { &gen_sprite_e::evd_shader, "x_size", 0, &def_x_size, ET_INT, 0x0, sizeof(int), -1, 0xa54, -1, -1, 0, ME_INT, 0 };
evalue_def_t gen_sprite_e::evd_y_size = { &gen_sprite_e::evd_x_size, "y_size", 0, &def_y_size, ET_INT, 0x0, sizeof(int), -1, 0xa58, -1, -1, 0, ME_INT, 0 };
evalue_def_t gen_sprite_e::evd_x_tile = { &gen_sprite_e::evd_y_size, "x_tile", 0, &def_x_tile, ET_REAL, 0x0, 4, -1, 0xa5c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t gen_sprite_e::evd_y_tile = { &gen_sprite_e::evd_x_tile, "y_tile", 0, &def_y_tile, ET_REAL, 0x0, 4, -1, 0xa60, -1, -1, 0, ME_REAL, 0 };
evalue_def_t gen_sprite_e::evd_sprite_type = { &gen_sprite_e::evd_y_tile, "sprite_type", 0, &def_sprite_type, ET_ENUM, 0x0, sizeof(int), -1, 0xa64, -1, -1, 0, ME_INT, (void *)enum_sprite_type };
