// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/actor_groundfire_e.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include <stdlib.h>
#include <string.h>

const char *classname_actor_groundfire = "actor_groundfire";

actor_groundfire_e::actor_groundfire_e()
{
	type_user |= 0x400;
	strcpy(name, classname_actor_groundfire);
	end_time = 0.0f;
	glow.shader = 0;
	touched = false;
	burning = false;
	flame_shader = 0;
	next_flame = 0;
	for (int i = 0; i < 32; i++)
		flames[i].used = false;
	gravity_scale = 1.0f;
	field_13b4.set(0.0f, -350.0f, 0.0f);
	field_13c0.set(0.0f, -200.0f, 0.0f);
	field_13a4.set(0.0f, 0.0f, 0.0f);
}

actor_groundfire_e::~actor_groundfire_e()
{
}

void actor_groundfire_e::destroy()
{
	actor_mover_e::destroy();
	if (glow.shader)
		ci_dec_refs(glow.shader);
	glow.shader = 0;
	if (flame_shader)
		ci_dec_refs(flame_shader);
	flame_shader = 0;
}

void actor_groundfire_e::c_handler()
{
	float now = get_time();
	float tdelta = get_tdelta();
	time_step = tdelta;
	vec3_t hit(0.0f, 0.0f, 0.0f);
	vec3_t from;
	from = mass.r_position;
	vec3_t to;
	to = from - vec3_t(0.0f, mass.dimensions[1] * 4.0f, 0.0f);
	if (phys_bound_collide(server, from, to, vec3_t(1.0f, 1.0f, 1.0f), &hit, &mass.stop_matcher, &mass.stop_matcher))
		gravity_disabled = true;
	else
		gravity_disabled = false;
	update_flames();
	if (now > end_time || touched) {
		if (!replicated)
			srv_kill(server, this);
	}
}

void actor_groundfire_e::init()
{
	actor_mover_e::init();
	damage = 1.0f;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(2, 0x2000, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	flame_shader = mm_precache("shaders/effects/fire.shd");
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings)
		gravity_scale = settings->gravity_scale * 0.01f;
	field_13b4 *= gravity_scale;
	field_13c0 *= gravity_scale;
	time_step = 0.0f;
	end_time = (float)server->loc_time + 5.0f;
	glow.shader = mm_precache("shaders/effects/pbe.shd");
	glow.size = 80.0f;
	glow.alpha = 1.0f;
	glow.pos.set(0.0f, 0.0f, 0.0f);
	glow.corners[0][0] = -1.0f;
	glow.corners[0][1] = 1.0f;
	glow.corners[0][2] = 0.0f;
	glow.texcoords[0].set(0.0f, 0.0f);
	glow.colors[0] = 0xffffffff;
	glow.corners[1][0] = 1.0f;
	glow.corners[1][1] = 1.0f;
	glow.corners[1][2] = 0.0f;
	glow.texcoords[1].set(1.0f, 0.0f);
	glow.colors[1] = 0xffffffff;
	glow.corners[2][0] = -1.0f;
	glow.corners[2][1] = -1.0f;
	glow.corners[2][2] = 0.0f;
	glow.texcoords[2].set(0.0f, 1.0f);
	glow.colors[2] = 0xffffffff;
	glow.corners[3][0] = 1.0f;
	glow.corners[3][1] = 1.0f;
	glow.corners[3][2] = 0.0f;
	glow.texcoords[3].set(1.0f, 0.0f);
	glow.colors[3] = 0xffffffff;
	glow.corners[4][0] = 1.0f;
	glow.corners[4][1] = -1.0f;
	glow.corners[4][2] = 0.0f;
	glow.texcoords[4].set(1.0f, 1.0f);
	glow.colors[4] = 0xffffffff;
	glow.corners[5][0] = -1.0f;
	glow.corners[5][1] = -1.0f;
	glow.corners[5][2] = 0.0f;
	glow.texcoords[5].set(0.0f, 1.0f);
	glow.colors[5] = 0xffffffff;
}

void actor_groundfire_e::touch(colldesc_t *desc)
{
	if (burning)
		return;
	entity_t *entity = desc->entity;
	if (!touched && (entity->type & 2)) {
		touched = true;
		((class_137000 *)entity)->vf_102(0, 10.0f, vec3_t(0.0f, 0.0f, 0.0f), this, this);
	}
}

void actor_groundfire_e::vf_131()
{
	float count;
	if (game_module->sub_e8030() == 2)
		count = 8.0f;
	else if (game_module->sub_e8030() == 1)
		count = 6.0f;
	else
		count = 4.0f;
	float half = count * 0.5f;
	burning = true;
	for (int i = 0; i < (int)count; i++) {
		float number = i + 1;
		float t;
		if (number <= half)
			t = i / (half - 1.0f);
		else
			t = (i - half) / (half - 1.0f);
		vec3_t dir;
		ypr_2_cartes(&dir, mass.c_rotation);
		if (number <= half) {
			dir.negate();
		}
		float turn = t * 16.0f;
		dir.rotate_yaw(-8.0f + turn);
		dir *= 100.0f;
		vec3_t pos(t * 80.0f - 40.0f, 0.0f, 0.0f);
		if (number > half)
			pos = vec3_t(-pos[0], 0.0f, 0.0f);
		pos.rotate_yaw(mass.c_rotation[1]);
		pos += get_world_pos();
		pos += dir * ((rand() % 50) * 0.01f);
		groundfire_flame_t *flame = add_flame();
		if (!flame)
			return;
		flame->leader = true;
		flame->velocity = dir;
		flame->size = ((rand() % 250) * 0.001f + 1.5f);
		flame->pos = pos + vec3_t(0.0f, flame->size * 20.0f, 0.0f);
		flame->life = 2.0f;
		flame->fade_life = 0.5f;
		flame->field_38 = 2;
		flame->alpha = 1.0f;
		flame->fade = 2.0f;
		flame->field_34 = 2;
		flame->phase = (rand() % 1000) * 0.1f;
		flame->trail_time = 0.0f;
		flame->shrink = 0.0f;
	}
	float left = end_time - (float)server->loc_time;
	if (left < 5.0f) {
		float saved = time_step;
		time_step = 5.0f - left;
		update_flames();
		time_step = saved;
	}
}

void actor_groundfire_e::draw_glow()
{
	float now = get_time();
	if (glow.shader) {
		glow.alpha -= (float)server->loc_tdelta;
		float alpha = glow.alpha;
		if (alpha < 0.0f)
			alpha = 0.0f;
		int c = (int)(alpha * 255.0f);
		unsigned long color = (((255 << 8 | c) << 8 | c) << 8) | c;
		glow.colors[0] = color;
		glow.colors[1] = color;
		glow.colors[2] = color;
		glow.colors[3] = color;
		glow.colors[4] = color;
		glow.colors[5] = color;
		float size = glow.size;
		glow.vertices[0][0] = -size;
		glow.vertices[0][1] = size;
		glow.vertices[0][2] = 0.0f;
		glow.vertices[1][0] = size;
		glow.vertices[1][1] = size;
		glow.vertices[1][2] = 0.0f;
		glow.vertices[2][0] = -size;
		glow.vertices[2][1] = -size;
		glow.vertices[2][2] = 0.0f;
		glow.vertices[3][0] = size;
		glow.vertices[3][1] = size;
		glow.vertices[3][2] = 0.0f;
		glow.vertices[4][0] = size;
		glow.vertices[4][1] = -size;
		glow.vertices[4][2] = 0.0f;
		glow.vertices[5][0] = -size;
		glow.vertices[5][1] = -size;
		glow.vertices[5][2] = 0.0f;
		vec3_t rotation;
		rend_get_camera(&rotation);
		rotation = get_world_pos() - rotation;
		rotation.normalize();
		cartes_2_ypr(&rotation, rotation);
		matrix_t m;
		m.unify();
		m.translate(get_world_pos() + vec3_t(0.0f, 50.0f, 0.0f));
		m.rotate(vec3_t(0.0f, rotation[1], 0.0f));
		rend_push_mult(&m, &m);
		vec3_t *vertices = glow.vertices;
		vec2_t *texcoords = glow.texcoords;
		unsigned long *colors = glow.colors;
		rend_cache_render(0x45, 0, 2, end_time - now, G_TRIANGLE_LIST, glow.shader, 6, 0, &vertices, &colors, &texcoords, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}

void actor_groundfire_e::update_flames()
{
	if (!flame_shader)
		return;
	for (int i = 0; i < 32; i++) {
		groundfire_flame_t *flame = &flames[i];
		if (!flame->used)
			continue;
		if (flame->shrink > 0.0f) {
			float size = V_MAX(0.75f, flame->size - time_step * flame->shrink);
			flame->pos[1] -= (flame->size - size) * 20.0f;
			flame->size = size;
		}
		flame->life -= time_step;
		if (flame->life <= 0.0f)
			flame->used = false;
		if (flame->used) {
			if (flame->leader)
				add_trail(flame);
			burn(flame);
			flame->pos += flame->velocity * time_step;
			if (flame->life <= flame->fade_life) {
				flame->alpha = V_MIN(1.0f, V_MAX(0.0f, flame->alpha - flame->fade * time_step));
			}
		}
	}
}

void actor_groundfire_e::add_trail(groundfire_flame_t *flame)
{
	float age = (float)get_time() - flame->trail_time;
	vec3_t way(0.0f, 0.0f, 0.0f);
	float step = 0.01f;
	if (game_module->sub_e8030() < 2)
		step = 0.02f;
	else if (game_module->sub_e8030() < 1)
		step = 0.05f;
	if (age > step) {
		if (flame->trail_time > 0.0f)
			way = flame->velocity * age;
		int count = (int)(way.length() * 0.02f);
		for (int i = 0; i < count; i++) {
			groundfire_flame_t *piece = add_flame();
			if (!piece)
				return;
			piece->leader = false;
			piece->velocity.set(0.0f, 0.0f, 0.0f);
			piece->size = flame->size;
			piece->pos = flame->pos - way * ((float)i / count);
			piece->life = flame->life;
			piece->fade_life = flame->fade_life;
			piece->field_38 = flame->field_38;
			piece->alpha = flame->alpha;
			piece->fade = flame->fade;
			piece->field_34 = 0;
			piece->phase = (rand() % 1000) * 0.1f;
			piece->shrink = 1.0f;
		}
		if (count || flame->trail_time == 0.0f)
			flame->trail_time = server->loc_time;
	}
}

void actor_groundfire_e::draw(const vec3_t &camera)
{
	actor_mover_e::draw(camera);
	draw_glow();
	draw_flames(camera);
}

void actor_groundfire_e::draw_flames(const vec3_t &camera)
{
	if (flame_shader) {
		vec3_t origin(0.0f, 0.0f, 0.0f);
		sprite_t sprite;
		sprite.rotation = 0.0f;
		sprite.uv0.set(0.0f, 0.0f);
		sprite.uv1.set(1.0f, 1.0f);
		for (int i = 0; i < 32; i++) {
			groundfire_flame_t *flame = &flames[i];
			if (flame->used) {
				sprite.size = flame->size;
				unsigned char c = (unsigned char)(flame->alpha * 255.0f);
				sprite.color = (((c << 8 | c) << 8 | c) << 8) | c;
				sprite.pos = flame->pos;
				rend_sprite(flame_shader, origin, 255.0f, 1, &sprite, 0.2f, 0.2f, 0, (float)get_time() + flame->phase);
			}
		}
	}
}

groundfire_flame_t *actor_groundfire_e::add_flame()
{
	groundfire_flame_t *flame = &flames[next_flame];
	if (!flame->used) {
		flame->used = true;
		flame->field_34 = 0;
		next_flame++;
		if (next_flame >= 32)
			next_flame = 0;
		return flame;
	}
	return 0;
}

void actor_groundfire_e::burn(groundfire_flame_t *flame)
{
	if (!flame)
		return;
	vec3_t from = flame->pos;
	vec3_t to = from + flame->velocity * time_step;
	vec3_t hit;
	if (phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.stop_matcher) && flame->leader) {
		vdatalist_t *history = phys_collide_history(server);
		int count = history->get_count();
		vdatalist_t::node_t *node = 0;
		if (count > 0)
			node = history->get_first();
		for (int i = 0; i < count; i++) {
			if (!node)
				break;
			colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(node);
			if (desc) {
				entity_t *entity = desc->entity;
				if ((entity->type & 2) && !(entity->type_user & 0x20))
					((class_137000 *)entity)->vf_102(8, damage, vec3_t(0.0f, 0.0f, 0.0f), this, this);
			}
		}
	}
}

void actor_groundfire_e::store_user_state(void *file)
{
	int version = 1;
	actor_mover_e::store_user_state(file);
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &mass.r_position, sizeof(vec3_t));
	vfs_write(file, &mass.c_rotation, sizeof(vec3_t));
	vfs_write(file, &gravity_scale, sizeof(float));
	vfs_write(file, &field_13b4, sizeof(vec3_t));
	vfs_write(file, &field_13c0, sizeof(vec3_t));
	vfs_write(file, &damage, sizeof(float));
	vfs_write(file, &touched, sizeof(bool));
	vfs_write(file, &burning, sizeof(bool));
	vfs_write(file, &glow.alpha, sizeof(float));
	float left = end_time - (float)get_time();
	vfs_write(file, &left, sizeof(left));
}

void actor_groundfire_e::restore_user_state(void *file)
{
	int version;
	actor_mover_e::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &mass.r_position, sizeof(vec3_t));
	vfs_read(file, &mass.c_rotation, sizeof(vec3_t));
	vfs_read(file, &gravity_scale, sizeof(float));
	vfs_read(file, &field_13b4, sizeof(vec3_t));
	vfs_read(file, &field_13c0, sizeof(vec3_t));
	vfs_read(file, &damage, sizeof(float));
	vfs_read(file, &touched, sizeof(bool));
	vfs_read(file, &burning, sizeof(bool));
	vfs_read(file, &glow.alpha, sizeof(float));
	vfs_read(file, &end_time, sizeof(end_time));
	end_time += (float)server->loc_time;
	if (burning)
		vf_131();
}
