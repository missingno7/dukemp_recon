// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/sprite_explosion_e.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"

const char *classname_sprite_explosion = "sprite_explosion";

sprite_explosion_e::sprite_explosion_e()
{
	type |= 0x200000;
	storeable_state = false;
	start_time = 0.0f;
	end_time = 0.0f;
	elapsed = 0.0f;
	last_time = 0.0f;
	shader = 0;
	mass.physics = 0;
}

sprite_explosion_e::~sprite_explosion_e()
{
}

void sprite_explosion_e::destroy()
{
	entity_t::destroy();
	if (shader) {
		ci_dec_refs(shader);
	}
	shader = 0;
}

void sprite_explosion_e::init()
{
	object_e::init();
	start_time = server->loc_time;
	end_time = start_time + 5.0f;
	shader = mm_precache("shaders/particles/explo.shd");
	for (int i = 0; i < 10; i++) {
		puffs[i].shader = shader;
		puffs[i].time = 0.0f;
		puffs[i].life = (rand() % 101) * 0.01f + 0.15f;
		puffs[i].alpha = 1.0f;
		puffs[i].fade_time = puffs[i].life * 0.5f;
		puffs[i].fade = 1.0f / puffs[i].fade_time;
		puffs[i].rise = (rand() % 301) * 0.1f + 30.0f;
		float x = (rand() % 101) - 50.0f;
		float y = (rand() % 71) - 20.0f;
		float z = (rand() % 101) - 50.0f;
		puffs[i].pos.set(x, y, z);
		puffs[i].size = (rand() % 300) * 0.1f + 20.0f;
		puffs[i].corners[0][0] = -1.0f;
		puffs[i].corners[0][1] = 1.0f;
		puffs[i].corners[0][2] = 0.0f;
		puffs[i].texcoords[0].set(0.0f, 0.0f);
		puffs[i].colors[0] = 0xffffffff;
		puffs[i].corners[1][0] = 1.0f;
		puffs[i].corners[1][1] = 1.0f;
		puffs[i].corners[1][2] = 0.0f;
		puffs[i].texcoords[1].set(1.0f, 0.0f);
		puffs[i].colors[1] = 0xffffffff;
		puffs[i].corners[2][0] = -1.0f;
		puffs[i].corners[2][1] = -1.0f;
		puffs[i].corners[2][2] = 0.0f;
		puffs[i].texcoords[2].set(0.0f, 1.0f);
		puffs[i].colors[2] = 0xffffffff;
		puffs[i].corners[3][0] = 1.0f;
		puffs[i].corners[3][1] = 1.0f;
		puffs[i].corners[3][2] = 0.0f;
		puffs[i].texcoords[3].set(1.0f, 0.0f);
		puffs[i].colors[3] = 0xffffffff;
		puffs[i].corners[4][0] = 1.0f;
		puffs[i].corners[4][1] = -1.0f;
		puffs[i].corners[4][2] = 0.0f;
		puffs[i].texcoords[4].set(1.0f, 1.0f);
		puffs[i].colors[4] = 0xffffffff;
		puffs[i].corners[5][0] = -1.0f;
		puffs[i].corners[5][1] = -1.0f;
		puffs[i].corners[5][2] = 0.0f;
		puffs[i].texcoords[5].set(0.0f, 1.0f);
		puffs[i].colors[5] = 0xffffffff;
	}
}

void sprite_explosion_e::handler()
{
	object_e::handler();
	float now = server->loc_time;
	elapsed = now - last_time;
	last_time = now;
	if (now >= end_time && !replicated)
		srv_kill(server, this);
}

void sprite_explosion_e::draw(const vec3_t &camera)
{
	entity_t::draw(camera);
	if (!shader)
		return;
	float dt = get_tdelta();
	vec3_t view_pos(0.0f, 0.0f, 0.0f);
	if (wm_get_object) {
		object_e *view = (object_e *)wm_get_object(0);
		if (view && (view->type & 2) && (view->type_user & 0x200))
			view_pos = view->get_world_pos();
	}
	for (int i = 0; i < 10; i++) {
		if (puffs[i].life > 0.0f) {
			unsigned long color;
			puffs[i].life -= dt;
			puffs[i].pos[1] += dt * puffs[i].rise;
			if (puffs[i].life <= puffs[i].fade_time) {
				puffs[i].alpha -= dt * puffs[i].fade;
				puffs[i].alpha -= dt * puffs[i].fade;
				if (puffs[i].alpha < 0.0f)
					puffs[i].alpha = 0.0f;
				if (puffs[i].alpha > 1.0f)
					puffs[i].alpha = 1.0f;
				int c = (int)(puffs[i].alpha * 255.0f);
				color = (((255 << 8 | c) << 8 | c) << 8) | c;
			} else {
				color = 0xffffffff;
			}
			float size = puffs[i].size;
			for (int j = 0; j < 6; j++) {
				puffs[i].vertices[j][0] = size * puffs[i].corners[j][0];
				puffs[i].vertices[j][1] = size * puffs[i].corners[j][1];
				puffs[i].vertices[j][2] = puffs[i].pos[2];
				puffs[i].colors[j] = color;
			}
			float time = puffs[i].time;
			puffs[i].time += dt;
			vec3_t pos = puffs[i].pos + get_world_pos();
			matrix_t m;
			m.unify();
			m.translate(pos);
			if (wm_get_object)
				wm_get_object(0);
			matrix_t turn;
			turn.unify();
			vec3_t direction = pos - view_pos;
			cartes_2_ypr(&direction, direction);
			turn.rotate(direction);
			m.rotate(direction);
			rend_push_mult(&m, &m);
			vec3_t *vertices = puffs[i].vertices;
			vec2_t *texcoords = puffs[i].texcoords;
			unsigned long *colors = puffs[i].colors;
			rend_cache_render(0x45, 0, 2, time, G_TRIANGLE_LIST, puffs[i].shader, 6, 0, &vertices, &colors, &texcoords, 0, 0, 0, 0, 0.0f, 0);
			rend_pop();
		}
	}
}
