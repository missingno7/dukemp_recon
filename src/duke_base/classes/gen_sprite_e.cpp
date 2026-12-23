// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/gen_sprite_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"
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

void gen_sprite_e::init()
{
	object_e::init();
	field_a68 = mm_precache(shader);

	uvs[2].set(0.0f, 0.0f);
	uvs[3].set(x_tile, 0.0f);
	uvs[0].set(x_tile, y_tile);
	uvs[1].set(0.0f, y_tile);
	colors[0] = 0xffffffff;
	colors[1] = 0xffffffff;
	colors[2] = 0xffffffff;
	colors[3] = 0xffffffff;
	radius = __max(x_size, y_size);

	if (sprite_type == 4) {
		int i;
		for (i = 0; i < 4; i++)
			corners[i] = mass.r_position;
		for (i = 0; i < 4; i++)
			corners2[i] = mass.r_position;

		corners[2][1] += y_size;
		corners[3][1] += y_size;
		vec3_t width(x_size * 0.5f, 0.0f, 0.0f);
		corners[1] += width;
		corners[2] += width;
		corners[0] -= width;
		corners[3] -= width;

		corners2[2][1] += y_size;
		corners2[3][1] += y_size;
		vec3_t depth(0.0f, 0.0f, x_size * 0.5f);
		corners2[1] -= depth;
		corners2[2] -= depth;
		corners2[0] += depth;
		corners2[3] += depth;
	}
}

void gen_sprite_e::draw(const vec3_t &)
{
	vec3_t side, height;
	update_transforms();

	if (sprite_type < 3) {
		vec3_t axis;
		for (int i = 0; i < 4; i++)
			corners[i] = mass.r_position;
		corners[2][sprite_type] += y_size;
		corners[3][sprite_type] += y_size;

		vec3_t camera;
		rend_get_camera(&camera);
		vec3_t dir;
		dir = camera - mass.r_position;
		switch (sprite_type) {
		case 2:
			axis.set(0.0f, 0.0f, 1.0f);
			break;
		case 1:
			axis.set(0.0f, 1.0f, 0.0f);
			break;
		case 0:
			axis.set(1.0f, 0.0f, 0.0f);
			break;
		}
		side.cross_product(dir, axis);
		side.normalize_fast();
		side *= x_size * 0.5f;
		corners[1] += side;
		corners[2] += side;
		corners[0] -= side;
		corners[3] -= side;
	}
	if (sprite_type == 3) {
		const matrix_t *matrix = rend_camera_matrix();
		for (int i = 0; i < 4; i++) {
			corners[i] = mass.r_position;
			mult_point_matrixf(&corners[i], &corners[i], matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		}
		side.set(x_size * 0.5f, 0.0f, 0.0f);
		height.set(0.0f, y_size * 0.5f, 0.0f);
		corners[2] -= side;
		corners[2] += height;
		corners[3] += side;
		corners[3] += height;
		corners[0] += side;
		corners[0] -= height;
		(corners[1] -= side) -= height;
	}

	vec3_t *points = corners;
	unsigned long *point_colors = colors;
	vec2_t *point_uvs = uvs;
	rend_cache_render(0x45, 1, sprite_type == 3, 0.0f, G_TRIANGLE_FAN, field_a68, 4, 0, &points, &point_colors, &point_uvs, 0, 0, 0, &mass.r_position, radius, 0);
	if (sprite_type == 4) {
		points = corners2;
		rend_cache_render(0x45, 1, 0, 0.0f, G_TRIANGLE_FAN, field_a68, 4, 0, &points, &point_colors, &point_uvs, 0, 0, 0, &mass.r_position, radius, 0);
	}
}

evalue_def_t *gen_sprite_e::get_evalue_root()
{
	return &evd_sprite_type;
}

const char *gen_sprite_e::get_classname()
{
	return "gen_sprite";
}



