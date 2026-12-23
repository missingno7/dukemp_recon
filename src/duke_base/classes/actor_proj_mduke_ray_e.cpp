// Names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_mduke_ray_e.h"
#include "game/gen/actor_camera_e.h"
#include "game/api.h"
#include "p3/if_ci.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include <math.h>
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_mduke_ray = "actor_proj_mduke_ray";

actor_proj_mduke_ray_e::actor_proj_mduke_ray_e()
{
	firing = false;
	for (int i = 0; i < 2; i++)
		ray_shaders[i] = 0;
	max_length = 10000.0f;
	frame_time = 0.0f;
	next_damage_time = 0.0f;
	loop_sound = 0;
	fire_sound = 0;
	ray_scale = 1.0f;
	damaging = true;
	flash_shader = 0;
	waves.add_triangle(20.0f, 100.0f, 30.0f, 0.0f);
	waves.add(10.0f, 200.0f, 10.0f, 0.0f);
}

actor_proj_mduke_ray_e::~actor_proj_mduke_ray_e()
{
	for (int i = 0; i < 2; i++) {
		mduke_ray_mesh_t *mesh = &meshes[i];
		if (mesh->points)
			mem_sys_free(mesh->points);
		mesh->points = 0;
		if (mesh->waved)
			mem_sys_free(mesh->waved);
		mesh->waved = 0;
		if (mesh->indices)
			mem_sys_free(mesh->indices);
		mesh->indices = 0;
		if (mesh->uvs)
			mem_sys_free(mesh->uvs);
		mesh->uvs = 0;
	}
}

void actor_proj_mduke_ray_e::destroy()
{
	class_12da78::destroy();
	for (int i = 0; i < 2; i++) {
		if (ray_shaders[i])
			ci_dec_refs(ray_shaders[i]);
		ray_shaders[i] = 0;
	}
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
	if (loop_sound)
		snd_delete(loop_sound);
	loop_sound = 0;
	if (fire_sound)
		snd_delete(fire_sound);
	fire_sound = 0;
}

void actor_proj_mduke_ray_e::init()
{
	class_12da78::init();
	float time = get_time();
	spawn_time = time;
	mass.physics = 0;
	loop_sound = snd_new("sounds/e08/weap/mduke_ray_loop.ogg", 5, server);
	fire_sound = snd_new("sounds/e08/weap/mduke_ray_fire.ogg", 1, server);
	if (loop_sound && fire_sound) {
		snd_distances(loop_sound, 1000.0f, 10000.0f);
		snd_distances(fire_sound, 1000.0f, 10000.0f);
	}
	sub_49650();
	field_cdc = true;
	flash_shader = mm_precache("models/e08/monst/mechnukem_ray_flash.shd");
	flash_pos[0].set(150.0f, -150.0f, 0.0f);
	flash_pos[1].set(150.0f, 150.0f, 0.0f);
	flash_pos[2].set(-150.0f, -150.0f, 0.0f);
	flash_pos[3].set(150.0f, 150.0f, 0.0f);
	flash_pos[4].set(-150.0f, 150.0f, 0.0f);
	flash_pos[5].set(-150.0f, -150.0f, 0.0f);
	flash_uv[0].set(0.0f, 0.0f);
	flash_uv[1].set(1.0f, 0.0f);
	flash_uv[2].set(0.0f, 1.0f);
	flash_uv[3].set(1.0f, 0.0f);
	flash_uv[4].set(1.0f, 1.0f);
	flash_uv[5].set(0.0f, 1.0f);
}

void actor_proj_mduke_ray_e::c_handler()
{
	class_12da78::c_handler();
	if (loop_sound) {
		snd_position(loop_sound, ray_start);
		snd_rate(loop_sound, __max(0.25f, ray_scale));
	}
	if (firing) {
		if (loop_sound && !snd_playing(loop_sound)) {
			snd_play(loop_sound);
			return;
		}
	}
	if (!firing) {
		if (loop_sound && snd_playing(loop_sound))
			snd_stop(loop_sound);
	}
}

void actor_proj_mduke_ray_e::sub_498d0()
{
	if (fire_sound) {
		snd_position(fire_sound, ray_start);
		snd_play(fire_sound);
	}
}

void actor_proj_mduke_ray_e::vf_136()
{
	ray_end = ray_target;
	vec3_t dir(0.0f, 0.0f, 0.0f);
	dir = ray_target - ray_start;
	dir.normalize();
	if (firing) {
		mass.coll_matcher.reset_rules(true);
		mass.stop_matcher.reset_rules(true);
		mass.coll_matcher.deny_superset(2, 0x1000, false);
		mass.coll_matcher.deny_superset(2, 0x400, false);
		mass.coll_matcher.deny_superset(2, 0x800, false);
		mass.coll_matcher.deny_superset(2, 0x1000000, false);
		mass.coll_matcher.deny_superset(2, 0x800000, false);
		mass.coll_matcher.deny_superset(0x100, 0, false);
		mass.coll_matcher.deny_superset(0x100, 0x10000, false);
		mass.stop_matcher.deny_superset(0x100, 0x10000, false);
		mass.coll_matcher.deny_superset(0x100, 0x20000, false);
		mass.stop_matcher.deny_superset(0x100, 0x20000, false);
		if (!damaging)
			mass.coll_matcher.deny_superset(2, 0, false);
		mass.stop_matcher.inherit(&mass.coll_matcher);
		sub_38fc0(&mass.coll_matcher);
		sub_38fc0(&mass.stop_matcher);
		vec3_t hit;
		bool blocked = phys_ray_collide(server, ray_start, ray_target, &hit, &mass.stop_matcher, &mass.coll_matcher);
		vdatalist_t::node_t *node = phys_collide_history(server)->get_first();
		if (node) {
			colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(node);
			if (desc) {
				float time = (float)server->loc_time;
				if ((desc->entity->type & 2) && time >= next_damage_time && damaging) {
					next_damage_time = time + 0.2f;
					((class_137000 *)desc->entity)->vf_102(0, 15.0f, dir, this, this);
				}
				if (blocked) {
					ray_end = hit;
					if (desc->entity->type_user & 0x10)
						ray_end += dir * 15.0f;
				}
			}
		}
	}
}

void actor_proj_mduke_ray_e::sub_49650()
{
	ray_shaders[0] = mm_precache("models/e08/monst/mechnukem_ray1.shd");
	ray_shaders[1] = mm_precache("models/e08/monst/mechnukem_ray2.shd");
	max_length = 1450.0f;
	for (int m = 0; m < 2; m++) {
		mduke_ray_mesh_t *mesh = &meshes[m];
		mesh->width = 25.0f;
		mesh->spacing = 50.0f;
		mesh->segments = 30;
		mesh->vertex_count = 60;
		mesh->index_count = 174;
		mesh->points = new vec3_t[mesh->vertex_count];
		mesh->waved = new vec3_t[mesh->vertex_count];
		mesh->uvs = new vec2_t[mesh->vertex_count];
		mesh->indices = new unsigned short[mesh->index_count];
		for (int i = 0; i < 30; i++) {
			int v = i * 2;
			float z = i * 50.0f;
			meshes[m].points[v].set(0.0f, 25.0f, z);
			meshes[m].points[v + 1].set(0.0f, -25.0f, z);
			float u = z * 0.02f;
			meshes[m].uvs[v].set(u, 0.0f);
			meshes[m].uvs[v + 1].set(u, 1.0f);
			if (i < 29) {
				int k = i * 6;
				meshes[m].indices[k] = v;
				meshes[m].indices[k + 1] = v + 3;
				meshes[m].indices[k + 2] = v + 1;
				meshes[m].indices[k + 3] = v;
				meshes[m].indices[k + 4] = v + 2;
				meshes[m].indices[k + 5] = v + 3;
			}
		}
	}
}

void actor_proj_mduke_ray_e::touch(colldesc_t *desc)
{
	class_12da78::touch(desc);
}

void actor_proj_mduke_ray_e::draw(const vec3_t &a1)
{
	actor_camera_e *camera = game_module->sub_e70e0(server);
	axial_t axial;
	vec3_t offset;
	vec3_t angles;
	if (!firing)
		return;
	vf_136();
	if (ray_start.dist_squared(ray_end) > 0.001f) {
		rend_set_projection_type((projection_mode_t)1);
		if (game_module->sub_e6eb0())
			rend_line_plain(0xff7777, ray_start, ray_end);
		if (!ray_shaders)
			return;
		axial.unify();
		axial.translate(ray_start);
		vec3_t dir;
		dir = ray_end - ray_start;
		float length = dir.length();
		cartes_2_ypr(&dir, dir);
		axial.rotate(dir);
		vec3_t eye;
		rend_get_camera(&eye);
		mult_point_matrix(&eye, &eye, &axial.inverse, 1, 12, 12);
		eye[2] = 0.0f;
		vec3_t roll(0.0f, 0.0f, (float)-(atan2(eye[1], eye[0]) * 57.29577791868205));
		axial.rotate(roll);
		rend_push_mult(&axial.matrix, &axial.inverse);
		for (int m = 0; m < 2; m++) {
			for (int i = 0; i < meshes[m].vertex_count; i++)
				meshes[m].waved[i] = meshes[m].points[i];
			waves.apply((float)server->loc_time, meshes[m].waved, meshes[m].waved, meshes[m].vertex_count, length);
			int count = (int)(length / meshes[m].spacing) * 6;
			if (count > meshes[m].index_count)
				count = meshes[m].index_count;
			rend_cache_render(0x8005, 0, 0, 0.0f, (g_type)0, ray_shaders[m], meshes[m].vertex_count, count, &meshes[m].waved, 0, &meshes[m].uvs, 0, 0, meshes[m].indices, 0, 0.0f, 0);
		}
		rend_pop();
	}
	if (flash_shader) {
		offset.set(0.0f, 0.0f, 0.0f);
		angles.set(0.0f, 0.0f, 0.0f);
		if (camera) {
			offset = camera->get_world_pos() - ray_start;
			offset.normalize();
			angles = offset;
			cartes_2_ypr(&angles, angles);
			offset *= 50.0f;
		}
		axial.unify();
		axial.translate(ray_start);
		axial.translate(offset);
		axial.rotate(angles);
		axial.scale(vec3_t(ray_scale, ray_scale, ray_scale));
		rend_push_mult(&axial.matrix, &axial.inverse);
		vec3_t *pos = flash_pos;
		vec2_t *uv = flash_uv;
		rend_cache_render(5, 0, 0, 0.0f, (g_type)0, flash_shader, 6, 0, &pos, 0, &uv, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
	if (ray_start.dist_squared(ray_end) > 0.001f && flash_shader) {
		offset = vec3_t(0.0f, 0.0f, 0.0f);
		angles = vec3_t(0.0f, 0.0f, 0.0f);
		if (camera) {
			offset = camera->get_world_pos() - ray_end;
			offset.normalize();
			angles = offset;
			cartes_2_ypr(&angles, angles);
			offset *= 50.0f;
		}
		axial.unify();
		axial.translate(ray_end);
		axial.translate(offset);
		axial.rotate(angles);
		if (damaging)
			axial.scale(vec3_t(0.5f, 0.5f, 0.5f));
		rend_push_mult(&axial.matrix, &axial.inverse);
		vec3_t *pos = flash_pos;
		vec2_t *uv = flash_uv;
		rend_cache_render(5, 0, 0, 0.0f, (g_type)0, flash_shader, 6, 0, &pos, 0, &uv, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}

void actor_proj_mduke_ray_e::sub_4a240(bool on)
{
	if (!firing) {
		if (on)
			sub_498d0();
	}
	firing = on;
}
