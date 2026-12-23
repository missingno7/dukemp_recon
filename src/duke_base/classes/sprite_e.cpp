// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/sprite_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include "game/game_types.h"
#include "p3/if_rend.h"
#include <stddef.h>

static const float def_x_scale = 1.0f;
static const float def_y_scale = 1.0f;
static vec3_t def_position(0.0f, 0.0f, 0.0f);

evalue_def_t sprite_e::evd_position = { &object_e::evd_useable, "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t sprite_e::evd_shader = { &sprite_e::evd_position, "shader", 0, "", ET_SHADER, 0x0, 64, -1, offsetof(sprite_e, shader), -1, -1, 0, ME_STRING, 0 };
evalue_def_t sprite_e::evd_x_scale = { &sprite_e::evd_shader, "x_scale", 0, &def_x_scale, ET_REAL, 0x0, 4, -1, offsetof(sprite_e, x_scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t sprite_e::evd_y_scale = { &sprite_e::evd_x_scale, "y_scale", 0, &def_y_scale, ET_REAL, 0x0, 4, -1, offsetof(sprite_e, y_scale), -1, -1, 0, ME_REAL, 0 };

sprite_e::sprite_e()
{
	shader[0] = 0;
	x_scale = def_x_scale;
	y_scale = def_y_scale;
	field_a5c = 0;
	mass.physics = 0;
}

evalue_def_t *sprite_e::get_evalue_root()
{
	return &evd_y_scale;
}

const char *sprite_e::get_classname()
{
	return "sprite";
}

void sprite_e::destroy()
{
	if (field_a5c) {
		ci_dec_refs(field_a5c);
	}
}

void sprite_e::init()
{
	object_e::init();
	field_a5c = mm_precache(shader);
}

void sprite_e::draw(const vec3_t &)
{
	sprite_t sprite;
	sprite.pos = mass.r_position;
	sprite.color = 0xffffffff;
	sprite.size = 1.0f;
	sprite.rotation = 0.0f;
	sprite.uv0[0] = 0.0f;
	sprite.uv0[1] = 0.0f;
	sprite.uv1[0] = 1.0f;
	sprite.uv1[1] = 1.0f;
	vec3_t origin(0.0f, 0.0f, 0.0f);
	rend_sprite(field_a5c, origin, 64.0f, 1, &sprite, x_scale, y_scale, 0, -1.0f);
}
