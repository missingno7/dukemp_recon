// Names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_gray_e.h"
#include "game/gen/actor_proj_fm_bolt_e.h"
#include "game/gen/actor_weap_gray_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "game/alloc_array.h"
#include "game/pack_color.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "pmd/engine_inline.h"
#include <math.h>
#include <stdlib.h>

const char *classname_actor_proj_gray = "actor_proj_gray";

static const float ray_radius = 10.0f;	// 0x12e98c, own constants of this file; names ours
static const float damage_interval = 0.2f;	// 0x12e990

actor_proj_gray_e::actor_proj_gray_e()
{
	active = false;
	weapon = 0;
	for (int i = 0; i < 2; i++)
		ray_shaders[i] = 0;
	max_length = 10000.0f;
	meshes[0].phase_1 = 0.0f;
	meshes[0].speed_1 = 4.0f;
	meshes[0].height_1 = 2.0f;
	meshes[0].step_1 = 0.45f;
	meshes[0].phase_2 = 0.0f;
	meshes[0].speed_2 = 15.0f;
	meshes[0].height_2 = 2.0f;
	meshes[0].step_2 = 0.8f;
	meshes[1].phase_1 = 0.0f;
	meshes[1].speed_1 = 4.0f;
	meshes[1].height_1 = 5.0f;
	meshes[1].step_1 = 0.45f;
	meshes[1].phase_2 = 0.0f;
	meshes[1].speed_2 = 10.0f;
	meshes[1].height_2 = 5.0f;
	meshes[1].step_2 = 0.8f;
	field_ccc = 0.0f;
	next_damage_time = 0.0f;
	start_glow.shader = 0;
	end_glow.shader = 0;
	damage = 1.0f;
	active_changed = true;
	next_hit_particle = 0.0f;
	next_particle = 0.0f;
	field_e10 = 0.0f;
}

actor_proj_gray_e::~actor_proj_gray_e()
{
	for (int i = 0; i < 2; i++) {
		gray_ray_mesh_t *mesh = &meshes[i];
		if (mesh->points)
			mem_sys_free(mesh->points);
		mesh->points = 0;
		if (mesh->waved)
			mem_sys_free(mesh->waved);
		mesh->waved = 0;
		if (mesh->indices)
			mem_sys_free(mesh->indices);
		mesh->indices = 0;
		if (mesh->normals)
			mem_sys_free(mesh->normals);
		mesh->normals = 0;
		if (mesh->uvs)
			mem_sys_free(mesh->uvs);
		mesh->uvs = 0;
		if (mesh->colors)
			mem_sys_free(mesh->colors);
		mesh->colors = 0;
	}
}

void actor_proj_gray_e::destroy()
{
	class_12da78::destroy();
	for (int i = 0; i < 2; i++) {
		if (ray_shaders[i])
			ci_dec_refs(ray_shaders[i]);
		ray_shaders[i] = 0;
	}
	if (start_glow.shader)
		ci_dec_refs(start_glow.shader);
	start_glow.shader = 0;
	if (end_glow.shader)
		ci_dec_refs(end_glow.shader);
	end_glow.shader = 0;
	if (hit_sound)
		snd_delete(hit_sound);
	hit_sound = 0;
	particles.release();
}

void actor_proj_gray_e::init()
{
	class_12da78::init();
	float time = (float)server->loc_time;
	spawn_time = time;
	mass.physics = false;
	init_meshes();
	start_glow.visible = true;
	start_glow.shader = mm_precache("shaders/particles/glopptest.shd");
	start_glow.pos[0].set(0.0f, 20.0f, -20.0f);
	start_glow.pos[1].set(0.0f, 20.0f, 20.0f);
	start_glow.pos[2].set(0.0f, -20.0f, -20.0f);
	start_glow.pos[3].set(0.0f, 20.0f, 20.0f);
	start_glow.pos[4].set(0.0f, -20.0f, 20.0f);
	start_glow.pos[5].set(0.0f, -20.0f, -20.0f);
	start_glow.uv[0].set(0.0f, 0.0f);
	start_glow.uv[1].set(1.0f, 0.0f);
	start_glow.uv[2].set(0.0f, 1.0f);
	start_glow.uv[3].set(1.0f, 0.0f);
	start_glow.uv[4].set(1.0f, 1.0f);
	start_glow.uv[5].set(0.0f, 1.0f);
	start_glow.color[0] = 0x77ffffff;
	start_glow.color[1] = 0x77ffffff;
	start_glow.color[2] = 0x77ffffff;
	start_glow.color[3] = 0x77ffffff;
	start_glow.color[4] = 0x77ffffff;
	start_glow.color[5] = 0x77ffffff;
	end_glow.visible = false;
	end_glow.shader = mm_precache("shaders/particles/glopptest.shd");
	end_glow.pos[0].set(0.0f, 20.0f, -20.0f);
	end_glow.pos[1].set(0.0f, 20.0f, 20.0f);
	end_glow.pos[2].set(0.0f, -20.0f, -20.0f);
	end_glow.pos[3].set(0.0f, 20.0f, 20.0f);
	end_glow.pos[4].set(0.0f, -20.0f, 20.0f);
	end_glow.pos[5].set(0.0f, -20.0f, -20.0f);
	end_glow.uv[0].set(0.0f, 0.0f);
	end_glow.uv[1].set(1.0f, 0.0f);
	end_glow.uv[2].set(0.0f, 1.0f);
	end_glow.uv[3].set(1.0f, 0.0f);
	end_glow.uv[4].set(1.0f, 1.0f);
	end_glow.uv[5].set(0.0f, 1.0f);
	end_glow.color[0] = 0x77ffffff;
	end_glow.color[1] = 0x77ffffff;
	end_glow.color[2] = 0x77ffffff;
	end_glow.color[3] = 0x77ffffff;
	end_glow.color[4] = 0x77ffffff;
	end_glow.color[5] = 0x77ffffff;
	hit_sound = snd_new("sounds/e03/weap/gr_hit.ogg", 1, server);
	particles.set_shader("shaders/particles/glopptest.shd");
	particles.alloc(50, 0);
	particles.gravity.set(0.0f, -700.0f, 0.0f);
	particles.coll_matcher.reset_rules(false);
	particles.stop_matcher.reset_rules(false);
	particles.stop_matcher.deny_superset(0x100, 0x10000, false);
	particles.stop_matcher.deny_superset(0x100, 0x20000, false);
	particles.stop_matcher.accept_superset(0x100, 0, true);
}

void actor_proj_gray_e::init_meshes()
{
	ray_shaders[0] = mm_precache("shaders/particles/proj_glopp_ray.shd");
	ray_shaders[1] = mm_precache("shaders/particles/proj_glopp_ray_2.shd");
	max_length = 290.0f;
	for (int m = 0; m < 2; m++) {
		gray_ray_mesh_t *mesh = &meshes[m];
		float alpha = 1.0f;
		mesh->width = 9.0f;
		mesh->spacing = 10.0f;
		mesh->segments = 30;
		mesh->vertex_count = 60;
		mesh->index_count = 174;
		mesh->points = alloc_array<vec3_t>(mesh->segments * 2);
		mesh->waved = alloc_array<vec3_t>(mesh->vertex_count);
		mesh->normals = alloc_array<vec3_t>(mesh->vertex_count);
		mesh->uvs = alloc_array<vec2_t>(mesh->vertex_count);
		mesh->indices = (unsigned short *)alloc_bytes(mesh->index_count * sizeof(unsigned short));
		mesh->colors = (unsigned long *)alloc_bytes(mesh->vertex_count * sizeof(unsigned long));
		int i;
		for (i = 0; i < 30; i++) {
			int j = i * 2;
			mesh->points[j].set(0.0f, 9.0f, i * 10.0f);
			mesh->points[j + 1].set(0.0f, -9.0f, i * 10.0f);
			float u = mesh->points[j][2] * 0.05f;
			mesh->uvs[j].set(u, 0.0f);
			mesh->uvs[j + 1].set(u, 1.0f);
			if (i >= 26) {
				alpha -= 0.25f;
				if (alpha < 0.0f)
					alpha = 0.0f;
			}
			int c = (int)(alpha * 255.0f);
			mesh->colors[j] = PACK_COLOR(c, c, c, 255);
			mesh->colors[j + 1] = PACK_COLOR(c, c, c, 255);
		}
		for (i = 0; i < 29; i++) {
			int k = i * 6;
			int j = i * 2;
			mesh->indices[k] = j;
			mesh->indices[k + 1] = j + 3;
			mesh->indices[k + 2] = j + 1;
			mesh->indices[k + 3] = j;
			mesh->indices[k + 4] = j + 2;
			mesh->indices[k + 5] = j + 3;
		}
	}
}

void actor_proj_gray_e::c_handler()
{
	class_12da78::c_handler();
	particles.origin = get_world_pos();
	particles.radius_squared = 100.0f;
	particles.update(server);
}

void actor_proj_gray_e::vf_137()
{
	if (active != true && weapon && weapon->field_cac && rand() % 20 == 0) {
		float time = (float)server->loc_time;
		if (time < next_particle)
			return;
		next_particle = time + 0.1f;
		vec3_t pos;
		vec3_t velocity;
		weapon->sub_56910(&pos, &velocity);
		psys_particle_t *p = particles.add_particle();
		if (!p)
			return;
		p->pos = pos;
		p->velocity = velocity;
		vec3_t dir(0.0f, 0.0f, 1.0f);
		vec3_t turn(((rand() % 21) - 10.0f), ((rand() % 21) - 10.0f), 0.0f);
		dir.rotate(turn);
		cartes_2_ypr(&turn, p->velocity);
		dir.rotate(turn);
		p->velocity = dir;
		p->velocity *= ((rand() % 30) + 10.0f);
		p->life = 2.0f;
		p->size = 1.0f;
		p->shrink = 0.0f;
		p->gravity = true;
		p->additive = 1;
		p->alpha = 1.0f;
		p->fade = 0.5f;
		p->collision = 2;
		p->is_trail = 0;
	}
}

// The contacts of phys_collide_history. Existence and names of the helpers are inferred: the number of symbols decides the order of a sum in vf_136.
static inline vdatalist_t::node_t *next_contact(vdatalist_t *history, vdatalist_t::node_t *node) { return history->get_next(node); }
static inline colldesc_t *get_contact(vdatalist_t::node_t *node) { return (colldesc_t *)vdatalist_t::get_data(node); }

void actor_proj_gray_e::vf_136()
{
	vec3_t hit;
	if (active && weapon) {
		weapon->sub_56710();
		active_changed = false;
		ray_end = field_bec;
		vec3_t dir = ray_end.normalize();
		ray_end *= max_length;
		ray_start = field_be0;
		ray_end += ray_start;
		mass.coll_matcher.reset_rules(true);
		mass.stop_matcher.reset_rules(true);
		mass.coll_matcher.deny_superset(2, 0x1000, false);
		mass.coll_matcher.deny_superset(2, 0x400, false);
		mass.coll_matcher.deny_superset(2, 0x800, false);
		mass.coll_matcher.deny_superset(2, 0x100, false);
		mass.coll_matcher.deny_superset(0x100, 0x10000, false);
		mass.coll_matcher.deny_superset(0x100, 0x20000, false);
		mass.stop_matcher.deny_superset(2, 2, false);
		mass.stop_matcher.deny_superset(2, 0x100, false);
		mass.stop_matcher.deny_superset(0x100, 0x10000, false);
		mass.stop_matcher.deny_superset(0x100, 0x20000, false);
		sub_38fc0(&mass.coll_matcher);
		sub_38fc0(&mass.stop_matcher);
		entity_base_t *shooter = sub_39920();
		if (shooter) {
			mass.coll_matcher.deny_ptr(shooter);
			mass.stop_matcher.deny_ptr(shooter);
		}
		colldesc_t *contact = phys_bound_test(server, ray_start, ray_end, vec3_t(ray_radius, ray_radius, ray_radius), &mass.stop_matcher, &mass.coll_matcher);
		if (!contact)
			contact = phys_ray_test(server, ray_start, ray_end, &mass.stop_matcher, &mass.coll_matcher);
		if (contact) {
			entity_t *target = 0;
			bool found = false;
			float nearest;
			vdatalist_t *history = phys_collide_history(server);
			vdatalist_t::node_t *node = history->get_first();
			if (!node)
				return;
			colldesc_t *desc = get_contact(node);
			if (!desc)
				return;
			entity_t *entity = desc->entity;
			hit = desc->local_pos;
			if (!entity)
				return;
			if (!(entity->type & 0x100) || !(entity->type & 0x400)) {
				class_137000 *owner = sub_398a0();
				if (owner && (owner->type & 2) && (hit - ray_start).length() < 20.0f) {
					vec3_t zero(0.0f, 0.0f, 0.0f);
					game_state_t *state = game_module->state;
					owner->vf_102(4, (float)((state->difficulty + 1) * 5), zero, this, sub_398a0());
				}
			}
			while (entity) {
				if (weapon && (entity == weapon || entity == weapon->owner)) {
					node = next_contact(history, node);
					if (!node)
						break;
					desc = get_contact(node);
					if (!desc)
						break;
					entity = desc->entity;
					continue;
				}
				if (sub_39860(entity) == true) {
					node = next_contact(history, node);
					if (!node)
						break;
					desc = get_contact(node);
					if (!desc)
						break;
					entity = desc->entity;
					continue;
				}
				float distance = vec3_dist_squared(desc->local_pos, ray_start);
				if (!found || distance < nearest) {
					nearest = distance;
					target = entity;
					found = true;
					hit = desc->local_pos;
				}
				node = next_contact(history, node);
				if (!node)
					break;
				desc = get_contact(node);
				if (!desc)
					break;
				entity = desc->entity;
			}
			if (target) {
				float time = (float)get_time();
				if ((target->type & 2) && time >= next_damage_time) {
					next_damage_time = damage_interval + time;
					((class_137000 *)target)->vf_102(4, damage_interval * damage, vec3_t(0.0f, 0.0f, 0.0f), this, sub_398a0());
					shock(target);
					if (hit_sound) {
						snd_position(hit_sound, ((object_e *)target)->get_world_pos());
						snd_play(hit_sound);
					}
				}
				ray_end = hit;
				if (target->type_user & 0x10)
					ray_end += dir * 15.0f;
				if (time > next_hit_particle) {
					next_hit_particle = time + 0.04f;
					psys_particle_t *p = particles.add_particle();
					if (p) {
						vec3_t back = ray_start - ray_end;
						vec3_t pos = field_bd4 + field_bec * back.length();
						back.normalize();
						p->pos = pos + back;
						p->velocity[0] = -dir[0];
						p->velocity[1] = -dir[1];
						p->velocity[1] = (rand() % 200) * 0.01f + 2.0f;
						p->velocity[2] = -dir[2];
						p->velocity.normalize();
						p->velocity *= (rand() % 200) + 70.0f;
						p->velocity.rotate_yaw((rand() % 91) - 45.0f);
						p->life = 2.0f;
						p->size = 1.0f;
						p->shrink = 0.0f;
						p->gravity = true;
						p->additive = 1;
						p->alpha = 1.0f;
						p->fade = 0.5f;
						p->collision = 2;
						p->is_trail = 0;
					}
				}
			}
		}
	}
}

void actor_proj_gray_e::draw(const vec3_t &camera)
{
	matrix_t matrix;
	matrix_t ray_matrix;
	vf_136();
	vf_137();
	particles.draw(camera, true);
	if (active && active_changed != true) {
		float time = (float)server->loc_time;
		if (time > field_e10)
			field_e10 = time + 0.1f;
		if (time > next_particle) {
			next_particle = time + 0.1f;
			psys_particle_t *p = particles.add_particle();
			if (p) {
				p->pos = ray_start;
				p->velocity = field_bec;
				vec3_t dir(0.0f, 0.0f, 1.0f);
				vec3_t turn((float)(rand() % 21) - 10.0f, (float)(rand() % 21) - 10.0f, 0.0f);
				dir.rotate(turn);
				cartes_2_ypr(&turn, p->velocity);
				dir.rotate(turn);
				p->velocity = dir;
				p->velocity *= (rand() % 30) + 10.0f;
				p->life = 2.0f;
				p->size = 1.0f;
				p->shrink = 0.0f;
				p->gravity = true;
				p->additive = 1;
				p->alpha = 1.0f;
				p->fade = 0.5f;
				p->collision = 2;
				p->is_trail = 0;
			}
		}
		if (game_module->sub_e6eb0()) {
			matrix.unify();
			rend_set_projection_type((projection_mode_t)1);
			rend_push_mult(&matrix, &matrix);
			rend_line_plain(0xff7777, ray_start, ray_end);
			rend_pop();
		}
		if (!ray_shaders)
			return;
		ray_matrix.unify();
		ray_matrix.translate(field_bd4);
		vec3_t angles;
		angles = ray_end - ray_start;
		float length = angles.length();
		length += ray_radius;
		cartes_2_ypr(&angles, angles);
		ray_matrix.rotate(angles);
		rend_push_mult(&ray_matrix, &ray_matrix);
		for (int m = 0; m < 2; m++) {
			int segments = meshes[m].segments;
			float frequency_1 = 1.0f / meshes[m].speed_1;
			meshes[m].phase_1 -= (float)(3.14f / frequency_1 * server->loc_tdelta);
			float frequency_2 = 1.0f / meshes[m].speed_2;
			meshes[m].phase_2 -= (float)(3.14f / frequency_2 * server->loc_tdelta);
			double wave_1 = sin(meshes[m].phase_1);
			float start = (float)wave_1 * meshes[m].height_1 + (float)sin(meshes[m].phase_2) * meshes[m].height_2;
			for (int i = 0; i < segments; i++) {
				int j = i * 2;
				meshes[m].waved[j] = meshes[m].points[j];
				meshes[m].waved[j + 1] = meshes[m].points[j + 1];
				float wave[2];
				wave[0] = (float)sin(i * meshes[m].step_1 + meshes[m].phase_1) * meshes[m].height_1;
				wave[1] = (float)sin(i * meshes[m].step_2 + meshes[m].phase_2) * meshes[m].height_2 + wave[0] - start;
				meshes[m].waved[j][1] += wave[1];
				meshes[m].waved[j + 1][1] += wave[1];
			}
			int needed = (int)(length / meshes[m].spacing) * 6;
			int count = meshes[m].index_count;
			if (count > needed)
				count = needed;
			if (count + 6 <= meshes[m].index_count) {
				meshes[m].waved[meshes[m].indices[count + 4]][2] = length;
				meshes[m].waved[meshes[m].indices[count + 5]][2] = length;
				count += 6;
			}
			vec3_t *pos = meshes[m].waved;
			vec3_t *normals = meshes[m].normals;
			vec2_t *uv = meshes[m].uvs;
			unsigned long *color = meshes[m].colors;
			rend_cache_render(0x8047, 0, 0, 0.0f, G_TRIANGLE_LIST, ray_shaders[m], meshes[m].vertex_count, count, &pos, &color, &uv, &normals, 0, meshes[m].indices, 0, 0.0f, 0);
		}
		if (start_glow.shader) {
			vec3_t *pos = start_glow.pos;
			vec2_t *uv = start_glow.uv;
			unsigned long *color = start_glow.color;
			rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, start_glow.shader, 6, 0, &pos, &color, &uv, 0, 0, 0, 0, 0.0f, 0);
		}
		if (length + 0.1f < max_length)
			end_glow.visible = true;
		else
			end_glow.visible = false;
		if (end_glow.visible == true && end_glow.shader) {
			matrix.unify();
			matrix.translate(vec3_t(0.0f, 0.0f, length));
			rend_push_mult(&matrix, &matrix);
			vec3_t *pos = end_glow.pos;
			vec2_t *uv = end_glow.uv;
			unsigned long *color = end_glow.color;
			rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, end_glow.shader, 6, 0, &pos, &color, &uv, 0, 0, 0, 0, 0.0f, 0);
			rend_pop();
		}
		rend_pop();
	}
}

void actor_proj_gray_e::touch(colldesc_t *desc)
{
	class_12da78::touch(desc);
}

void actor_proj_gray_e::sub_42770(bool on)
{
	active = on;
	active_changed = true;
}

void actor_proj_gray_e::shock(entity_t *target)
{
	actor_proj_fm_bolt_e *bolt = (actor_proj_fm_bolt_e *)game_module->sub_e9120(server, classname_actor_proj_fm_bolt, 0);
	bolt->finger_shader_name.set("shaders/particles/proj_gray.shd");
	bolt->flash_shader_name.set("shaders/particles/glopptest.shd");
	bolt->spark_shader_name.set("shaders/particles/spark.shd");
	bolt->sparks_enabled = false;
	if ((target->type & 2) && (target->type_user & 0x20) && (((class_12b838 *)target)->flags.explodes))
		bolt->sparks_enabled = true;
	bolt->field_1314 = 2.0f;
	bolt->target_time = 2.0f;
	bolt->init();
	bolt->mass.r_position = ((object_e *)target)->get_world_pos();
	bolt->damage = 0.0f;
	bolt->radius = 50.0f;
	bolt->single_bolt = false;
	bolt->spark_time = 200.0f;
	bolt->target_time = 2.0f;
	colldesc_t desc;
	desc.entity = target;
	bolt->touch(&desc);
}
