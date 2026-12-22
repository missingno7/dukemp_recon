// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/gen_sprite_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_x_size = 128;
static const int def_y_size = 128;
static const float def_x_tile = 1.0f;
static const float def_y_tile = 1.0f;
static const int def_sprite_type = 1;
static const char *enum_sprite_type[] = { "pivot rnd x-axis", (const char *)0, "pivot rnd y-axis", (const char *)1, "pivot rnd z-axis", (const char *)2, "pivot rnd all axes", (const char *)3, "x sprite", (const char *)4, 0 };
static vec3_t def_position(0.0f, 0.0f, 0.0f);

evalue_def_t gen_sprite_e::evd_position = { &object_e::evd_useable, "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t gen_sprite_e::evd_shader = { &gen_sprite_e::evd_position, "shader", 0, "", ET_SHADER, 0x0, 64, -1, offsetof(gen_sprite_e, shader), -1, -1, 0, ME_STRING, 0 };
evalue_def_t gen_sprite_e::evd_x_size = { &gen_sprite_e::evd_shader, "x_size", 0, &def_x_size, ET_INT, 0x0, sizeof(int), -1, offsetof(gen_sprite_e, x_size), -1, -1, 0, ME_INT, 0 };
evalue_def_t gen_sprite_e::evd_y_size = { &gen_sprite_e::evd_x_size, "y_size", 0, &def_y_size, ET_INT, 0x0, sizeof(int), -1, offsetof(gen_sprite_e, y_size), -1, -1, 0, ME_INT, 0 };
evalue_def_t gen_sprite_e::evd_x_tile = { &gen_sprite_e::evd_y_size, "x_tile", 0, &def_x_tile, ET_REAL, 0x0, 4, -1, offsetof(gen_sprite_e, x_tile), -1, -1, 0, ME_REAL, 0 };
evalue_def_t gen_sprite_e::evd_y_tile = { &gen_sprite_e::evd_x_tile, "y_tile", 0, &def_y_tile, ET_REAL, 0x0, 4, -1, offsetof(gen_sprite_e, y_tile), -1, -1, 0, ME_REAL, 0 };
evalue_def_t gen_sprite_e::evd_sprite_type = { &gen_sprite_e::evd_y_tile, "sprite_type", 0, &def_sprite_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(gen_sprite_e, sprite_type), -1, -1, 0, ME_INT, (void *)enum_sprite_type };

gen_sprite_e::gen_sprite_e()
{
	shader[0] = 0;
	x_size = 128;
	y_size = 128;
	x_tile = def_x_tile;
	y_tile = def_y_tile;
	field_a68 = 0;
	mass.physics = 0;
	sprite_type = 1;
}

void gen_sprite_e::destroy()
{
	if (field_a68) {
		ci_dec_refs(field_a68);
	}
}
