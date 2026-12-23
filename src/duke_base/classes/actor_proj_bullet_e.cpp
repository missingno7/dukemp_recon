// Names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_bullet_e.h"
#include <stdlib.h>
#include <string.h>
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "game/game_material.h"
#include "game/gen/breakable_adv_e.h"
#include "game/gen/monst_roachoid3_e.h"
#include "game/gen/particle_damage_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_material.h"
#include "p3/if_decal.h"

const char *classname_actor_proj_bullet = "actor_proj_bullet";

actor_proj_bullet_e::actor_proj_bullet_e()
{
	tracer = false;
	tracer_shader = 0;
	pending = true;
	damage = 10.0f;
	clip_to_frustum = true;
	tracer_changed = true;
	tracer_offset.set(0.0f, 0.0f, 0.0f);
	sound = 0;
	mass.physics = false;
	decal_count = 1;
	tracer_color = 0xffff0000;
}

actor_proj_bullet_e::~actor_proj_bullet_e()
{
}

void actor_proj_bullet_e::destroy()
{
	if (sound) {
		snd_delete(sound);
	}
	sound = 0;
	if (tracer_shader) {
		ci_dec_refs(tracer_shader);
	}
	tracer_shader = 0;
}

void actor_proj_bullet_e::init()
{
	class_12da78::init();
	spawn_time = get_time();
	expire_time = spawn_time + 3.0f;
	mass.coll_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.accept_superset(2, 0x400000, true);
	mass.stop_matcher.reset_rules(false);
	mass.stop_matcher.accept_superset(0x100, 0, true);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x200000, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
}

void actor_proj_bullet_e::c_handler()
{
	class_12da78::c_handler();
	trace();
	if (now >= expire_time) {
		vf_136();
	}
}

// Collects the three nearest contacts of the shot and hits them in order of distance. Names of the locals are ours.
// PROVEN by the registers: the step to the next contact stands twice in the loop (the copies are merged in the code).
void actor_proj_bullet_e::trace()
{
	if (!pending)
		return;
	pending = false;
	entity_base_t *player = sub_39920();
	if (player) {
		mass.coll_matcher.deny_ptr(player);
		mass.stop_matcher.deny_ptr(player);
	}
	start = mass.r_position;
	end = mass.position_velocity;
	if (clip_to_frustum == true) {
		end.normalize();
		float length = game_module->sub_e8540(start, end, 5000.0f);
		end *= length;
	}
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	end += start;
	vec3_t target = end;
	colldesc_t *desc = phys_ray_test(server, start, end, &mass.stop_matcher, &mass.coll_matcher);
	if (!desc)
		return;
	entity_t *entity = 0;
	int farthest = 0;
	float limit = 0.0f;
	vdatalist_t *history = phys_collide_history(server);
	vdatalist_t::node_t *node = history->get_first();
	if (node) {
		desc = (colldesc_t *)vdatalist_t::get_data(node);
		if (desc)
			entity = desc->entity;
	}
	hit_count = 0;
	while (entity) {
		if (((entity->type & 2) && (entity->type_user & 0x20) && field_bcc <= 1.0f && (entity->type_user & 0x80)) || sub_39860(entity)) {
			node = history->get_next(node);
			if (!node)
				break;
			desc = (colldesc_t *)vdatalist_t::get_data(node);
			if (!desc)
				break;
			entity = desc->entity;
			continue;
		}
		vec3_t value;
		vec3_sub(&value, desc->local_pos, start);
		vec3_t way = value;
		float distance = way.length_squared();
		if (hit_count < 3) {
			hits[hit_count].desc = desc;
			hits[hit_count].entity = entity;
			hits[hit_count].distance = distance;
			if (hit_count == 0) {
				limit = distance;
			} else if (distance < limit) {
				farthest = hit_count;
				limit = distance;
			}
			hit_count++;
		} else if (distance < limit) {
			hits[farthest].distance = distance;
			limit = distance;
			hits[farthest].desc = desc;
			hits[farthest].entity = entity;
		}
		node = history->get_next(node);
		if (!node)
			break;
		desc = (colldesc_t *)vdatalist_t::get_data(node);
		if (!desc)
			break;
		entity = desc->entity;
	}
	if (hit_count >= 2)
		qsort(hits, hit_count, sizeof(bullet_hit_t), compare_hits);
	if (hit_count > 0 && hits[0].entity && (hits[0].entity->type & 0x100))
		place_decals(start, target, desc);
	for (int i = 0; i < hit_count; i++) {
		hit(hits[i].entity, hits[i].desc);
		if (field_bcc <= 0.0f)
			break;
	}
	if (rand() % 10 < 8) {
		tracer = true;
		tracer_shader = mm_precache("shaders/effects/tracer.shd");
		if (!tracer_shader)
			tracer = false;
	}
}

int compare_hits(const void *a, const void *b)
{
	return (int)(((const bullet_hit_t *)a)->distance - ((const bullet_hit_t *)b)->distance);
}

void actor_proj_bullet_e::hit(entity_t *entity, colldesc_t *desc)
{
	if (entity && desc) {
		if (entity->type & 2) {
			float amount = damage;
			if (field_bcc < 1.0f)
				amount *= field_bcc;
			damage_source_t source;
			source.velocity = (end - start) * (float)get_tdelta();
			source.inflictor = this;
			source.attacker = sub_398a0();
			source.pos = desc->local_pos;
			source.blast = false;
			if (!(entity->type_user & 0x20) || ((class_12b838 *)entity)->state < 20) {
				if (amount > 0.0f) {
					((class_137000 *)entity)->vf_101(0, amount, &source);
					if (entity->get_classname() == classname_monst_roachoid3 && ((monst_roachoid3_e *)entity)->ducked) {
						sound = snd_new("sounds/e03/monst/hit_roachoid.ogg", 1, server);
						if (sound) {
							snd_position(sound, get_world_pos());
							snd_play(sound);
						}
					}
					if (source.attacker && (source.attacker->type & 2))
						source.attacker->vf_104(entity);
					game_module->sub_e8be0(entity, desc->local_pos, start - end);
					field_bcc -= 1.0f;
				}
			}
		} else if (entity->type & 1) {
			spawn_effects(desc, &desc->local_pos);
			bool hurt = true;
			if (strcmp(classname_breakable_adv, entity->get_classname()) == 0) {
				if (!((breakable_adv_e *)entity)->damage_type)
					hurt = false;
			} else if (strcmp("breakable", entity->get_classname()) == 0) {
				hurt = false;
			}
			if (hurt)
				((object_e *)entity)->damage(this, damage);
			field_bcc = 0.0f;
		}
		end = desc->local_pos;
	}
}

void actor_proj_bullet_e::spawn_effects(colldesc_t *desc, vec3_t *pos)
{
	if (desc) {
		int index = desc->material_idx;
		material_t *data = material_get_data(index);
		if (data) {
			game_material_t *material = (game_material_t *)data;
			if (material) {
				if (material->bullet_script.get_length() > 0) {
					object_e *effect = (object_e *)game_module->sub_e90e0(server, material->bullet_script.get_text(), 0);
					if (effect) {
						effect->mass.r_position = desc->local_pos;
						effect->mass.c_rotation.set(desc->plane[0], desc->plane[1], desc->plane[2]);
						effect->mass.c_rotation.normalize();
						cartes_2_ypr(&effect->mass.c_rotation, effect->mass.c_rotation);
						effect->set_transforms_dirty();
						if ((effect->type & 0x200000) && (effect->type_user & 0x1000))
							((particle_damage_e *)effect)->color.set(material->color_r, material->color_g, material->color_b);
					}
				}
				if (material->dust_script.get_length() > 0) {
					object_e *effect = (object_e *)game_module->sub_e90e0(server, material->dust_script.get_text(), 0);
					if (effect) {
						effect->mass.r_position = desc->local_pos;
						effect->mass.c_rotation.set(desc->plane[0], desc->plane[1], desc->plane[2]);
						effect->mass.c_rotation.normalize();
						cartes_2_ypr(&effect->mass.c_rotation, effect->mass.c_rotation);
						effect->set_transforms_dirty();
					}
				}
			}
		}
	}
}

void actor_proj_bullet_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	if (game_module->sub_e6eb0()) {
		matrix_t m;
		m.unify();
		rend_push_mult(&m, &m);
		rend_set_projection_type(PM_FRUSTUM);
		rend_line_plain(0xff7777, start, end);
		rend_pop();
	}
	if (tracer) {
		if ((float)get_time() - spawn_time > 0.02f)
			tracer = false;
		if (tracer_changed == true) {
			tracer_changed = false;
			vec3_t delta = end - start;
			vec3_t direction = delta;
			direction.normalize();
			float length = delta.length();
			vec3_t *origin = &start;
			vec3_t pos = *origin + tracer_offset;
			pos += direction * (((rand() % 100) * 0.005f + 0.25f) * length);
			vec3_t rotation;
			cartes_2_ypr(&rotation, direction);
			tracer_matrix.unify();
			tracer_matrix.translate(pos);
			tracer_matrix.rotate(rotation);
			float size = ((rand() % 100) * 0.000625f + 0.0925f) * length;
			tracer_vertices[0].set(0.0f, 2.5f, -size);
			tracer_vertices[1].set(0.0f, 2.5f, size);
			tracer_vertices[2].set(0.0f, -2.5f, -size);
			tracer_vertices[3].set(0.0f, 2.5f, size);
			tracer_vertices[4].set(0.0f, -2.5f, size);
			tracer_vertices[5].set(0.0f, -2.5f, -size);
			tracer_texcoords[0].set(0.0f, 0.0f);
			tracer_texcoords[1].set(1.0f, 0.0f);
			tracer_texcoords[2].set(0.0f, 1.0f);
			tracer_texcoords[3].set(1.0f, 0.0f);
			tracer_texcoords[4].set(1.0f, 1.0f);
			tracer_texcoords[5].set(0.0f, 1.0f);
			tracer_colors[0] = tracer_color;
			tracer_colors[1] = tracer_color;
			tracer_colors[2] = tracer_color;
			tracer_colors[3] = tracer_color;
			tracer_colors[4] = tracer_color;
			tracer_colors[5] = tracer_color;
		}
		rend_push_mult(&tracer_matrix, &tracer_matrix);
		vec3_t *vertices = tracer_vertices;
		vec2_t *texcoords = tracer_texcoords;
		unsigned long *colors = tracer_colors;
		rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, tracer_shader, 6, 0, &vertices, &colors, &texcoords, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}

void actor_proj_bullet_e::vf_131(const char *key, float value)
{
	if (strcmp("proj_damage", key) == 0) {
		damage = value;
	} else if (strcmp("clip_to_frustrum", key) == 0) {
		if (value > 0.0f)
			clip_to_frustum = true;
		else
			clip_to_frustum = false;
	}
}

// The linker folded this copy with actor_proj_fm_bolt_e::remove (0x3c820).
void actor_proj_bullet_e::vf_136()
{
	if (!pending_signal && !replicated)
		srv_kill(server, this);
}

void actor_proj_bullet_e::place_decals(const vec3_t &from, const vec3_t &to, colldesc_t *desc)
{
	tmatcher_t matcher, matcher2;
	decal_params_t params;
	if (desc) {
		material_t *data = material_get_data(desc->material_idx);
		if (data) {
			game_material_t *material = (game_material_t *)data;
			if (material) {
				game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
				matcher.reset_rules(false);
				matcher.deny_superset(0x100, 0x10000, false);
				matcher.deny_superset(0x100, 0x20000, false);
				matcher.accept_superset(0x100, 0, true);
				matcher2.reset_rules(false);
				matcher2.deny_ptr(this);
				for (int i = 0; i < decal_count; i++) {
					vec3_t pos = to;
					if (i == 0) {
						float d0 = (rand() % 100 - 50) * 0.1f;
						pos[0] += d0;
						float d1 = (rand() % 100 - 50) * 0.1f;
						pos[1] += d1;
						float d2 = (rand() % 100 - 50) * 0.1f;
						pos[2] += d2;
					} else {
						float d0 = (rand() % 100 - 50) * 0.5f;
						pos[0] += d0;
						float d1 = (rand() % 100 - 50) * 0.5f;
						pos[1] += d1;
						float d2 = rand() % 100 - 50;
						pos[2] += d2;
					}
					params.rotation = rand() % 360;
					params.color_1 = material->get_color();
					params.color_2 = material->get_color();
					decal_place(server, from, pos, &matcher, material->bullet_decal.get_text(), &params, 0, -1.0f);
				}
			}
		}
	}
}

void actor_proj_bullet_e::touch(colldesc_t *desc)
{
	class_12da78::touch(desc);
}
