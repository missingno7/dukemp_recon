// Names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/actor_proj_base_e.h"
#include <stdlib.h>
#include <string.h>
#include "p3/if_ci.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_base = "actor_proj_base";

actor_proj_base_e::actor_proj_base_e()
{
	state = 0;
	explosion.shader = 0;
	bolt.shader = 0;
	damage = 5.0f;
	lifetime = 1.0f;
}

actor_proj_base_e::~actor_proj_base_e()
{
}

void actor_proj_base_e::destroy()
{
	class_12da78::destroy();
	if (bolt.shader) {
		ci_dec_refs(bolt.shader);
	}
	bolt.shader = 0;
	if (explosion.shader) {
		ci_dec_refs(explosion.shader);
	}
	explosion.shader = 0;
}

void actor_proj_base_e::init()
{
	class_12da78::init();
	expire_time = (float)get_time() + lifetime;
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.accept_superset(2, 0x400000, true);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	explosion.shader = mm_precache("shaders/particles/proj_plasma_explo.shd");
	explosion.size = 1.0f;
	explosion.alpha = 1.0f;
	explosion.fade_speed = (rand() % 100 + 1) / 100 + 1.0f;
	explosion.pos.set(0.0f, 0.0f, 0.0f);
	explosion.corners[0][0] = -1.0f;
	explosion.corners[0][1] = 1.0f;
	explosion.corners[0][2] = 0.0f;
	explosion.texcoords[0].set(0.0f, 0.0f);
	explosion.colors[0] = 0xffffffff;
	explosion.corners[1][0] = 1.0f;
	explosion.corners[1][1] = 1.0f;
	explosion.corners[1][2] = 0.0f;
	explosion.texcoords[1].set(1.0f, 0.0f);
	explosion.colors[1] = 0xffffffff;
	explosion.corners[2][0] = -1.0f;
	explosion.corners[2][1] = -1.0f;
	explosion.corners[2][2] = 0.0f;
	explosion.texcoords[2].set(0.0f, 1.0f);
	explosion.colors[2] = 0xffffffff;
	explosion.corners[3][0] = 1.0f;
	explosion.corners[3][1] = 1.0f;
	explosion.corners[3][2] = 0.0f;
	explosion.texcoords[3].set(1.0f, 0.0f);
	explosion.colors[3] = 0xffffffff;
	explosion.corners[4][0] = 1.0f;
	explosion.corners[4][1] = -1.0f;
	explosion.corners[4][2] = 0.0f;
	explosion.texcoords[4].set(1.0f, 1.0f);
	explosion.colors[4] = 0xffffffff;
	explosion.corners[5][0] = -1.0f;
	explosion.corners[5][1] = -1.0f;
	explosion.corners[5][2] = 0.0f;
	explosion.texcoords[5].set(0.0f, 1.0f);
	explosion.colors[5] = 0xffffffff;
	bolt.shader = mm_precache("shaders/effects/pbe.shd");
	bolt.size = 20.0f;
	bolt.alpha = 1.0f;
	bolt.fade_speed = (rand() % 100 + 1) / 100 + 1.0f;
	bolt.pos.set(0.0f, 0.0f, 0.0f);
	bolt.corners[0][0] = -1.0f;
	bolt.corners[0][1] = 1.0f;
	bolt.corners[0][2] = 0.0f;
	bolt.texcoords[0].set(0.0f, 0.0f);
	bolt.colors[0] = 0xffffffff;
	bolt.corners[1][0] = 1.0f;
	bolt.corners[1][1] = 1.0f;
	bolt.corners[1][2] = 0.0f;
	bolt.texcoords[1].set(1.0f, 0.0f);
	bolt.colors[1] = 0xffffffff;
	bolt.corners[2][0] = -1.0f;
	bolt.corners[2][1] = -1.0f;
	bolt.corners[2][2] = 0.0f;
	bolt.texcoords[2].set(0.0f, 1.0f);
	bolt.colors[2] = 0xffffffff;
	bolt.corners[3][0] = 1.0f;
	bolt.corners[3][1] = 1.0f;
	bolt.corners[3][2] = 0.0f;
	bolt.texcoords[3].set(1.0f, 0.0f);
	bolt.colors[3] = 0xffffffff;
	bolt.corners[4][0] = 1.0f;
	bolt.corners[4][1] = -1.0f;
	bolt.corners[4][2] = 0.0f;
	bolt.texcoords[4].set(1.0f, 1.0f);
	bolt.colors[4] = 0xffffffff;
	bolt.corners[5][0] = -1.0f;
	bolt.corners[5][1] = -1.0f;
	bolt.corners[5][2] = 0.0f;
	bolt.texcoords[5].set(0.0f, 1.0f);
	bolt.colors[5] = 0xffffffff;
	bolt.time = 0.0f;
}

void actor_proj_base_e::c_handler()
{
	class_12da78::c_handler();
	if (!state && now >= expire_time) {
		vf_136();
	}
	if (state >= 2) {
		vf_136();
	}
}

void actor_proj_base_e::touch(colldesc_t *desc)
{
	if (state > 0)
		return;
	entity_t *entity = desc->entity;
	if (entity->type & 2) {
		if (sub_39860(entity) == true)
			return;
		((class_137000 *)entity)->vf_102(0, damage, mass.position_velocity, this, sub_398a0());
	}
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	vec3_t normal;
	sub_398b0(desc, &normal);
	rotation = normal;
	cartes_2_ypr(&rotation, rotation);
	state = 1;
}

void actor_proj_base_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	switch (state) {
	case 0:
		draw_bolt();
		return;
	case 1:
		draw_explosion();
		return;
	default:
		return;
	}
}

void actor_proj_base_e::draw_bolt()
{
	float dt = server->loc_tdelta;
	if (!bolt.shader)
		return;
	float time = bolt.time;
	bolt.time += dt;
	float rate = 1.0f / lifetime;
	rate *= dt;
	bolt.alpha -= rate * bolt.fade_speed;
	float alpha = bolt.alpha;
	if (alpha < 0.0f)
		alpha = 0.0f;
	int c = (int)(alpha * 255.0f);
	unsigned long color = (((255 << 8 | c) << 8 | c) << 8) | c;
	bolt.colors[0] = color;
	bolt.colors[1] = color;
	bolt.colors[2] = color;
	bolt.colors[3] = color;
	bolt.colors[4] = color;
	bolt.colors[5] = color;
	// Growth per second; written with a factor in both branches (the original holds a conversion of this product in both).
	if (bolt.size <= 20.0f)
		bolt.size += (dt * 1.0f);
	else
		bolt.size += (dt * 50.0f);
	float size = bolt.size;
	bolt.vertices[0][0] = -size;
	bolt.vertices[0][1] = size;
	bolt.vertices[0][2] = 0.0f;
	bolt.vertices[1][0] = size;
	bolt.vertices[1][1] = size;
	bolt.vertices[1][2] = 0.0f;
	bolt.vertices[2][0] = -size;
	bolt.vertices[2][1] = -size;
	bolt.vertices[2][2] = 0.0f;
	bolt.vertices[3][0] = size;
	bolt.vertices[3][1] = size;
	bolt.vertices[3][2] = 0.0f;
	bolt.vertices[4][0] = size;
	bolt.vertices[4][1] = -size;
	bolt.vertices[4][2] = 0.0f;
	bolt.vertices[5][0] = -size;
	bolt.vertices[5][1] = -size;
	bolt.vertices[5][2] = 0.0f;
	matrix_t m;
	m.unify();
	m.translate(get_world_pos());
	object_e *player = (object_e *)(wm_get_object ? wm_get_object(0) : 0);
	matrix_t view;
	view.unify();
	if (player && (player->type & 2) && (player->type_user & 0x200)) {
		vec3_t direction;
		direction = get_world_pos() - player->get_world_pos();
		cartes_2_ypr(&direction, direction);
		view.rotate(direction);
		m.rotate(direction);
	}
	rend_push_mult(&m, &m);
	vec3_t *vertices = bolt.vertices;
	vec2_t *texcoords = bolt.texcoords;
	unsigned long *colors = bolt.colors;
	rend_cache_render(0x45, 0, 2, time, G_TRIANGLE_LIST, bolt.shader, 6, 0, &vertices, &colors, &texcoords, 0, 0, 0, 0, 0.0f, 0);
	rend_pop();
}

void actor_proj_base_e::draw_explosion()
{
	float dt = server->loc_tdelta;
	if (!explosion.shader)
		return;
	explosion.alpha -= dt * (1.0f / 3.0f);
	float alpha = explosion.alpha;
	if (alpha < 0.0f)
		alpha = 0.0f;
	int c = (int)(alpha * 255.0f);
	unsigned long color = (((255 << 8 | c) << 8 | c) << 8) | c;
	explosion.colors[0] = color;
	explosion.colors[1] = color;
	explosion.colors[2] = color;
	explosion.colors[3] = color;
	explosion.colors[4] = color;
	explosion.colors[5] = color;
	float step = dt * 200.0f;
	explosion.size += step;
	if (explosion.size >= 75.0f)
		state = 2;
	proj_sprite_t *q = &explosion;
	float size = q->size;
	explosion.vertices[0][0] = -size;
	explosion.vertices[0][1] = size;
	explosion.vertices[0][2] = 0.0f;
	explosion.vertices[1][0] = size;
	explosion.vertices[1][1] = size;
	explosion.vertices[1][2] = 0.0f;
	explosion.vertices[2][0] = -size;
	explosion.vertices[2][1] = -size;
	explosion.vertices[2][2] = 0.0f;
	explosion.vertices[3][0] = size;
	explosion.vertices[3][1] = size;
	explosion.vertices[3][2] = 0.0f;
	explosion.vertices[4][0] = size;
	explosion.vertices[4][1] = -size;
	explosion.vertices[4][2] = 0.0f;
	explosion.vertices[5][0] = -size;
	explosion.vertices[5][1] = -size;
	explosion.vertices[5][2] = 0.0f;
	matrix_t m;
	m.unify();
	m.translate(get_world_pos());
	m.rotate(rotation);
	rend_push_mult(&m, &m);
	vec3_t *vertices = explosion.vertices;
	vec2_t *texcoords = explosion.texcoords;
	unsigned long *colors = explosion.colors;
	rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, explosion.shader, 6, 0, &vertices, &colors, &texcoords, 0, 0, 0, 0, 0.0f, 0);
	rend_pop();
}

void actor_proj_base_e::vf_131(const char *key, float value)
{
	if (strcmp("proj_damage", key) == 0)
		damage = value;
}

// The linker folded this copy with actor_proj_fm_bolt_e::remove (0x3c820).
void actor_proj_base_e::vf_136()
{
	if (!pending_signal && !replicated)
		srv_kill(server, this);
}
