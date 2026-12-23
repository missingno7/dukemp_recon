// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/arrow_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include <stdio.h>

const char *classname_arrow = "arrow";

static int arrow_count;

arrow_e *create_arrow(entity_proc_t *server, vec3_t pos, float rotation, bool on_ground, vec3_t ground_pos, float ground_yaw)
{
	arrow_e *arrow = (arrow_e *)game_module->sub_e9120(server, classname_arrow, 0);
	if (arrow) {
		sprintf(arrow->name, "arrow%02d", arrow_count++);
		arrow->sprite.pos = pos;
		arrow->sprite.rotation = rotation;
		arrow->on_ground = on_ground;
		arrow->ground_pos = ground_pos;
		arrow->ground_yaw = ground_yaw;
		arrow->init();
	}
	return arrow;
}

arrow_e::arrow_e()
{
	storeable_state = 0;
	shader = 0;
	ground_shader = 0;
	ground_vertices = 0;
	mass.physics = 0;
	sprite.pos.set(0.0f, 0.0f, 0.0f);
	sprite.rotation = 0.0f;
	sprite.color = 0xffffffff;
	sprite.size = 1.0f;
	sprite.uv0.set(0.0f, 0.0f);
	sprite.uv1.set(1.0f, 1.0f);
}

arrow_e::~arrow_e()
{
}

void arrow_e::destroy()
{
	entity_t::destroy();
	if (shader)
		ci_dec_refs(shader);
	shader = 0;
	if (ground_shader)
		ci_dec_refs(ground_shader);
	ground_shader = 0;
	if (ground_vertices)
		mem_sys_free(ground_vertices);
	ground_vertices = 0;
}

void arrow_e::draw(const vec3_t &)
{
	if (rend_sphere_visible(sprite.pos, 500.0f)) {
		if (shader)
			rend_sprite(shader, sprite.pos, 255.0f, 1, &sprite, 0.5f, 0.5f, false, -1.0f);
		if (on_ground && ground_shader) {
			vec3_t *v = ground_vertices;
			vec2_t *uv = (vec2_t *)(ground_vertices + 6);
			rend_cache_render(5, 0, 0, 0.0f, G_TRIANGLE_LIST, ground_shader, 6, 0, &v, 0, &uv, 0, 0, 0, 0, 0.0f, sprite.color);
		}
	}
}
