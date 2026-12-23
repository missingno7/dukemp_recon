// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/dist_fog_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include "p3/if_rend.h"
#include "p3/p3_asm.h"

static vec4_t def_color(128.0f, 128.0f, 128.0f, 0.0f);
static const float def_density = 0.1f;

evalue_def_t dist_fog_e::evd_color = { &area_e::evd_resource, "color", 0, &def_color, ET_COLOR, 0x0, 16, -1, offsetof(dist_fog_e, color), -1, -1, 0, ME_POINT, 0 };
evalue_def_t dist_fog_e::evd_density = { &dist_fog_e::evd_color, "density", 0, &def_density, ET_REAL, 0x0, 4, -1, offsetof(dist_fog_e, density), -1, -1, 0, ME_REAL, 0 };

// name ours, as in fog_area_e
inline unsigned long pack_color(float r, float g, float b)
{
	int ir = round_int(r);
	int ig = round_int(g);
	int ib = round_int(b);
	return (((0xffffff00 | ib) << 8 | ig) << 8) | ir;
}

// name ours
inline unsigned int byte_limit(unsigned int value)
{
	return value < 255 ? value : 255;
}

dist_fog_e::dist_fog_e()
{
	color = def_color;
	density = def_density;
	unk_a84 = 1;
	run_level = 1;
	field_a8c = 0;
}

evalue_def_t *dist_fog_e::get_evalue_root()
{
	return &evd_density;
}

const char *dist_fog_e::get_classname()
{
	return "dist_fog";
}

void dist_fog_e::init()
{
	object_e::init();
	fog_color = pack_color(color[0], color[1], color[2]);
}

void dist_fog_e::handler()
{
	world_e::handler();
}

void dist_fog_e::draw(const vec3_t &)
{
	vec3_t camera;
	rend_get_camera(&camera);
	if (inside(camera))
		rend_register_fog_area((fog_mode_t)3, density * 10.0f, inside_color(0.0f));
}

unsigned long dist_fog_e::inside_color(float)
{
	return ((0xffffff00 | byte_limit((unsigned int)color[2])) << 8 | byte_limit((unsigned int)color[1])) << 8 | byte_limit((unsigned int)color[0]);
}
