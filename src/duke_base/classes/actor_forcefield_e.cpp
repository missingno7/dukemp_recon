// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/loop_forever.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_defs.h"
#include "game/gen/actor_forcefield_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "p3/p3_collide.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>

const char *classname_actor_forcefield = "actor_forcefield";

static const float hit_mesh_size = 170.0f;
static const float shield_radius = 50.0f;

actor_forcefield_e::actor_forcefield_e()
{
	type_user |= 0x8000;
	mass.physics = 0;
	model = 0;
	anims[0] = anims[1] = anims[2] = 0;
	anim = 0;
	anim_state = 0;
	loop_sound = 0;
	hit_sounds[0] = hit_sounds[1] = hit_sounds[2] = 0;
	crouch_anim = 0;
	trail_shader = 0;
	trail_delay[0] = trail_delay[1] = trail_delay[2] = 0.0f;
	memset(trails, 0, sizeof(trails));
	memset(trail_bones, 0, sizeof(trail_bones));
	active = false;
	vf_98(vec3_t(shield_radius, shield_radius, shield_radius));
}

actor_forcefield_e::~actor_forcefield_e()
{
}

void actor_forcefield_e::init()
{
	class_137000::init();
	build_mesh(&hit_mesh, shield_radius, 16, hit_mesh_size);
	hit_shader = mm_precache("shaders/effects/player_ff_hem.shd");
	hits.init_mm(8, &game_module->mm);
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.coll_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	model = skmod_alloc("models/e01/powerups/duke_sphere.grn", 0, 0);
	if (model) {
		for (int i = 0; i < skmod_get_part_count(model); i++) {
			const char *name = skmod_get_part_name(model, i);
			if (!stricmp(name, "shieldbelt_spheres"))
				skmod_set_shader_by_name(model, "models/e01/powerups/shieldbelt_spheres.shd", i);
			else if (!stricmp(name, "shieldbelt_spheres_tail"))
				skmod_set_shader_by_name(model, "models/e01/powerups/shieldbelt_spheres_tail.shd", i);
		}
	}
	anims[0] = skmod_load_animation("models/e01/powerups/duke_sphere_open.grn");
	anims[1] = skmod_load_animation("models/e01/powerups/duke_sphere_idle.grn");
	anims[2] = skmod_load_animation("models/e01/powerups/duke_sphere_disband.grn");
	anims[3] = skmod_load_animation("models/e01/powerups/duke_sphere_crouch.grn");
	loop_sound = snd_new("sounds/e01/powerups/forcefield_loop.ogg", 4, server);
	hit_sounds[0] = snd_new("sounds/e01/powerups/forcefield_hit.ogg", 0, server);
	hit_sounds[1] = snd_new("sounds/e01/powerups/forcefield_hit.ogg", 0, server);
	hit_sounds[2] = snd_new("sounds/e01/powerups/forcefield_hit.ogg", 0, server);
	trail_shader = mm_precache("shaders/particles/forcefield_trail.shd");
	if (model) {
		trail_bones[0] = skmod_get_bone_index(model, "Rectangle03");
		trail_bones[1] = skmod_get_bone_index(model, "Rectangle04");
		trail_bones[2] = skmod_get_bone_index(model, "Rectangle05");
	}
}

void actor_forcefield_e::destroy()
{
	int i;

	class_137000::destroy();
	mem_sys_free(hit_mesh.xyz);
	mem_sys_free(hit_mesh.normals);
	mem_sys_free(hit_mesh.uv);
	mem_sys_free(hit_mesh.colors);
	mem_sys_free(hit_mesh.indices);
	ci_dec_refs(hit_shader);
	while (hits.get_count() > 0)
		mem_sys_free(hits.remove_first());
	for (i = 0; i < 4; i++) {
		if (anims[i])
			skmod_unload_animation(anims[i]);
	}
	if (loop_sound)
		snd_delete(loop_sound);
	for (i = 0; i < 3; i++) {
		if (hit_sounds[i])
			snd_delete(hit_sounds[i]);
	}
	ci_dec_refs(trail_shader);
	trail_shader = 0;
	skmod_free(model);
	model = 0;
}

void actor_forcefield_e::c_handler()
{
	float dt = server->loc_tdelta;
	class_137000::c_handler();
	fade_hits();
	actor_player_e *player;
	if (owner && (owner->type & 2) && (owner->type_user & 0x100)) {
		player = (actor_player_e *)owner;
	} else {
		player = 0;
		active = false;
	}
	if (player) {
		bool dead = player->field_111c->health <= 0;
		if (player->field_111c && !dead && player->field_111c->power[1] > 0.0f) {
			if (!active) {
				memset(trails, 0, sizeof(trails));
				for (int i = 0; i < 3; i++) {
					for (int j = 0; j < 8; j++) {
						trails[i][j].uv0.set(0.0f, 0.0f);
						trails[i][j].uv1.set(1.0f, 1.0f);
					}
				}
			}
			active = true;
			if (anim_state == 0 || anim_state == 3) {
				if (anim)
					skmod_release_anim(model, anim);
				anim = skmod_add_animation(model, anims[0]);
				skmod_set_anim_parm(model, anim, 3, 1.0);
				anim_state = 1;
			} else if (anim_state == 1 && anim && skmod_anim_finished(model, anim)) {
				skmod_release_anim(model, anim);
				anim = skmod_add_animation(model, anims[1]);
				skmod_set_anim_parm(model, anim, 3, loop_forever);
				skmod_set_anim_parm(model, anim, 4, 1.0);
				if (crouch_anim)
					skmod_remove_anim(model, crouch_anim);
				crouch_anim = skmod_add_animation(model, anims[3]);
				skmod_set_anim_parm(model, crouch_anim, 3, loop_forever);
				skmod_set_anim_parm(model, crouch_anim, 4, 0.0);
				anim_state = 2;
			}
		} else if (active == true) {
			if (anim_state == 2 && !dead) {
				skmod_remove_anim(model, anim);
				anim = skmod_add_animation(model, anims[2]);
				skmod_set_anim_parm(model, anim, 3, 1.0);
				skmod_remove_anim(model, crouch_anim);
				crouch_anim = 0;
				anim_state = 3;
			} else if (!anim || skmod_anim_finished(model, anim)) {
				active = false;
				if (anim)
					skmod_release_anim(model, anim);
				anim = 0;
				anim_state = 0;
			}
		}
		if (crouch_anim && anim) {
			float weight = skmod_get_anim_parm(model, crouch_anim, 4);
			if (anim_state == 2 && player->field_c10 == 4)
				weight = V_MIN(1.0f, weight + dt * 2.0f);
			else
				weight = V_MAX(0.0f, weight - dt * 2.0f);
			skmod_set_anim_parm(model, crouch_anim, 4, weight);
			skmod_set_anim_parm(model, anim, 4, 1.0f - weight);
		} else if (anim)
			skmod_set_anim_parm(model, anim, 4, 1.0);
	}
	if (active)
		update_trails();
	if (loop_sound && active && !snd_playing(loop_sound))
		snd_play(loop_sound);
	else if (loop_sound && !active && snd_playing(loop_sound))
		snd_stop(loop_sound);
}

void actor_forcefield_e::update_trails()
{
	float dt = server->loc_tdelta;
	for (int i = 0; i < 3; i++) {
		trail_delay[i] -= dt;
		for (int j = 0; j < 8; j++) {
			if (trail_delay[i] <= 0.0f && !trails[i][j].color) {
				matrix_t m;
				skmod_get_bone_transform(model, trail_bones[i], &m);
				m.mult_point(&trails[i][j].pos, vec3_t(0.0f, 0.0f, 0.0f));
				trails[i][j].pos += vec3_t((float)(rand() % 2), (float)(rand() % 2), (float)(rand() % 2));
				trails[i][j].size = (rand() % 25) * 0.01f + 0.75f;
				trails[i][j].color = 0xffffffff;
				trail_delay[i] = 0.012f;
			} else {
				trails[i][j].size = V_MAX(0.0f, trails[i][j].size - (float)server->loc_tdelta * 4.0f);
				char c = (char)(trails[i][j].size * 255.0f);
				trails[i][j].color = (c << 24) | (c << 16) | (c << 8) | c;
			}
		}
	}
}

void actor_forcefield_e::add_hit(vec3_t *rotation)
{
	if (active) {
		ff_hit_t *hit = new ff_hit_t;
		hit->rotation = *rotation;
		hits.append(hit);
		for (int i = 0; i < 3; i++) {
			if (hit_sounds[i] && !snd_playing(hit_sounds[i])) {
				snd_play(hit_sounds[i]);
				i = 3;
			}
		}
	}
}

void actor_forcefield_e::fade_hits()
{
	float dt = server->loc_tdelta;
	vptrlist_t::node_t *node = hits.get_first();
	while (node) {
		ff_hit_t *hit = (ff_hit_t *)node->ptr;
		vptrlist_t::node_t *pos = node;
		node = hits.get_next(node);
		unsigned char fade = (unsigned char)(dt * 765.0f);
		unsigned char alpha = hit->rgba[3];
		alpha -= __min(alpha, fade);
		hit->color = (__min(alpha, 255) << 24) | 0xffffff;
		if (!alpha) {
			delete hit;
			hits.remove_pos(pos);
		}
	}
}

void actor_forcefield_e::draw(const vec3_t &)
{
	vec3_t origin(0.0f, 0.0f, 0.0f);
	if (active && rend_sphere_visible(get_world_pos(), shield_radius * 2.0f)) {
		for (vptrlist_t::node_t *node = hits.get_first(); node; node = hits.get_next(node)) {
			ff_hit_t *hit = (ff_hit_t *)node->ptr;
			draw_hit(&hit_mesh, hit_shader, hit->rotation, hit->color);
		}
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		if (model)
			skmod_draw(model);
		if (trail_shader) {
			for (int i = 0; i < 3; i++)
				rend_sprite(trail_shader, origin, 255.0f, 8, trails[i], 0.1f, 0.1f, 0, -1.0f);
		}
		rend_pop();
	}
}

void actor_forcefield_e::build_mesh(ff_mesh_t *mesh, float radius, int n, float size)
{
	float half = size * 0.5f;
	float step = size / n;
	mesh->count = (n + 1) * (n + 1);
	mesh->xyz = (vec3_t *)mem_sys_alloc(mesh->count * sizeof(vec3_t));
	mesh->uv = (vec2_t *)mem_sys_alloc(mesh->count * sizeof(vec2_t));
	mesh->colors = (unsigned long *)mem_sys_alloc(mesh->count * sizeof(unsigned long));
	mesh->normals = (vec3_t *)mem_sys_alloc(mesh->count * sizeof(vec3_t));
	mesh->index_count = n * n * 6;
	mesh->indices = (unsigned short *)mem_sys_alloc(mesh->index_count * sizeof(unsigned short));
	int v = 0;
	for (float y = -half; y <= half; y += step) {
		for (float x = -half; x <= half; x += step) {
			mesh->xyz[v].set(0.0f, 0.0f, radius);
			mesh->xyz[v].rotate(vec3_t(x, y, 0.0f));
			mesh->normals[v] = mesh->xyz[v];
			mesh->normals[v].normalize();
			mesh->uv[v].set((y + half) / size, (x + half) / size);
			mesh->colors[v] = 0xffffffff;
			v++;
		}
	}
	memset(mesh->indices, 0xff, n * n * 6 * sizeof(unsigned short));
	for (int row = 0; row < n; row++) {
		for (int column = 0; column < n; column++) {
			unsigned short *index = &mesh->indices[(row * n + column) * 6];
			int first = row * (n + 1) + column;
			index[0] = first;
			index[1] = first + 1;
			index[2] = first + n + 2;
			index[3] = first + n + 2;
			index[4] = first + n + 1;
			index[5] = first;
		}
	}
}

void actor_forcefield_e::draw_hit(ff_mesh_t *mesh, c_item_t *shader, const vec3_t &rotation, unsigned long color)
{
	actor_player_e *player = 0;
	matrix_t m;
	if (owner && (owner->type & 2) && (owner->type_user & 0x100))
		player = (actor_player_e *)owner;
	m.unify();
	m.translate(get_world_pos());
	if (player && player->field_c10 == 4) {
		m.translate(vec3_t(0.0f, -(player->mass.dimensions[1] * 0.5f), 0.0f));
		m.scale(vec3_t(0.75f, 0.75f, 0.75f));
	}
	m.rotate(rotation);
	rend_push_mult(&m, &m);
	rend_cache_render(0x8007, 1, 0, 0.0f, G_TRIANGLE_LIST, shader, mesh->count, mesh->index_count, &mesh->xyz, 0, &mesh->uv, &mesh->normals, 0, mesh->indices, (vec3_t *)&get_world_pos(), shield_radius, color);
	rend_pop();
}
