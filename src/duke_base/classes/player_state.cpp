// The base class of the states of the player: what several states share. Class, file and member names are ours.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/anim_set.h"
#include "game/game_process.h"
#include "game/game_types.h"
#include "game/loop_forever.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/class_138490.h"
#include "game/gen/game_module_t.h"
#include "game/gen/monkey_bar_e.h"
#include "game/gen/mover_adv_e.h"

// How deep the player reaches over an edge, in parts of its own depth. Variables of their own in the original: the literal 0.25f is pooled at 0x126f68.
static const float edge_reach_far = 0.4f;
static const float edge_reach = 0.25f;

vec3_t player_state_t::sub_87fd0(actor_player_e *p, bool a2, vec3_t *view)
{
	vec3_t dir(0.0f, 0.0f, 0.0f);
	if (p->field_e4c.length_squared() < 0.001f) {
		if (!(p->field_e00 & PI_LOOK) && (p->field_e00 & PI_LEFT) && p->field_b1c)
			dir[2] = -1.0f;
		if (!(p->field_e00 & PI_LOOK) && (p->field_e00 & PI_RIGHT) && p->field_b1c)
			dir[2] += 1.0f;
		if (dir[2] * dir[2] > 0.0001 && p->field_b20) {
			bool back = p->field_b20->vf_114(p, view);
			dir.normalize();
			dir.rotate_yaw((*view)[1]);
			if (back)
				dir *= -1.0f;
		} else if (a2) {
			dir.set(0.0f, 0.0f, 1.0f);
			dir.rotate_yaw(p->mass.c_rotation[1]);
		}
	}
	return dir;
}

bool player_state_t::sub_88210(actor_player_e *p)
{
	vec3_t gravity;
	float now = p->server->loc_time;
	if (p->vf_100()[1] > 0.0f)
		return false;
	if (p->field_e4c.length_squared() > 0.001f)
		return false;
	if (now - p->field_e10 > 0.1f) {
		p->sub_77e60(0, 0);
		p->sub_775d0(3);
		p->field_e10 = now;
		p->field_e18 = 0.0f;
		p->field_e6c = p->mass.r_position;
		p->field_e78 = p->mass.r_position;
		p->field_e28 = 0.0f;
		if (p->sub_775b0(22) <= 0.0f) {
			p->apply_acceleration(vec3_t(0.0f, p->sub_775b0(1), 0.0f));
			for (vptrlist_t::node_t *node = p->field_eac->get_first(); node; node = node->next) {
				mover_adv_e *mover = (mover_adv_e *)node->ptr;
				p->field_e40 += vec3_t(mover->velocity[0], 0.0f, mover->velocity[2]);
			}
			if (p->on_ground && !p->sliding) {
				game_module->sub_e7e00(p, &gravity);
				p->force_insert(gravity, p->server->loc_tdelta);
			}
		}
	}
	return true;
}

void player_state_t::get_fire_dir(actor_player_e *p, vec3_t *dir)
{
	matrix_t m;
	int bone = skmod_get_bone_index(p->model_inst, "Bip01 Head");
	skmod_get_bone_transform(p->model_inst, bone, &m);
	vec3_t head(0.0f, 0.0f, 1.0f);
	m.mult_vector(&head, head);
	if (head[1] > 0.5f) {
		dir->set(0.0f, 0.95f, 0.05f);
		vec3_normalize(dir);
		dir->rotate_yaw(p->mass.c_rotation[1]);
	} else {
		ypr_2_cartes(dir, p->mass.c_rotation);
	}
}

void player_state_t::get_fire_origin(actor_player_e *p, vec3_t *pos)
{
	bool up = false;
	matrix_t m;
	int bone = skmod_get_bone_index(p->model_inst, "Bip01 Head");
	skmod_get_bone_transform(p->model_inst, bone, &m);
	vec3_t head(0.0f, 0.0f, 1.0f);
	m.mult_vector(&head, head);
	if (head[1] > 0.5f)
		up = true;
	if (p->field_c10 == 4)
		pos->set(0.0f, -(p->mass.dimensions[1] * 0.25f), 0.0f);
	else
		pos->set(0.0f, p->mass.dimensions[1] * 0.5f, 0.0f);
	if (up)
		*pos += vec3_t(0.0f, p->mass.dimensions[2] * 0.5f, 0.0f);
	else
		*pos += vec3_t(0.0f, 0.0f, p->mass.dimensions[2]);
	pos->rotate(p->mass.c_rotation);
	pos->add(p->get_world_pos());
	*pos += p->vf_100() * p->server->loc_tdelta;
}

bool player_state_t::start_anim(actor_player_e *p, anim_desc_t *anim, int slot)
{
	bool result = false;
	if (!anim->class_name[0] || !p->field_df0 || stricmp(anim->class_name, p->field_df0->name) == 0) {
		if (anim->anim) {
			p->field_d24[slot] = skmod_add_animation(p->model_inst, anim->anim);
			if (p->field_d24[slot]) {
				skmod_anim_priority(p->model_inst, p->field_d24[slot], anim->priority);
				skmod_set_anim_parm(p->model_inst, p->field_d24[slot], 2, anim->speed);
				skmod_set_anim_parm(p->model_inst, p->field_d24[slot], 4, anim->weight);
				skmod_set_anim_parm(p->model_inst, p->field_d24[slot], 6, anim->ease_in_time);
				skmod_set_anim_parm(p->model_inst, p->field_d24[slot], 5, anim->ease_in);
				skmod_set_anim_parm(p->model_inst, p->field_d24[slot], 8, anim->ease_out_time);
				skmod_set_anim_parm(p->model_inst, p->field_d24[slot], 7, anim->ease_out);
				skmod_set_anim_parm(p->model_inst, p->field_d24[slot], 3, anim->loop);
				p->field_d54[slot] = anim->special;
				result = true;
			}
		}
	}
	return result;
}

bool player_state_t::start_transition(actor_player_e *p, anim_desc_t *anim, int slot)
{
	int free_slot = -1;
	bool match = true;
	if (anim->class_name[0] && p->field_df0 && stricmp(anim->class_name, p->field_df0->name) != 0)
		match = false;
	for (int i = 0; i < 12 && free_slot == -1; i++) {
		if (!p->field_c94[i])
			free_slot = i;
	}
	if (match && free_slot > -1 && anim->anim) {
		skmod_anim_t *a = skmod_add_animation(p->model_inst, anim->anim);
		if (a) {
			skmod_anim_priority(p->model_inst, a, anim->priority);
			skmod_set_anim_parm(p->model_inst, a, 2, anim->speed);
			skmod_set_anim_parm(p->model_inst, a, 5, anim->ease_in);
			skmod_set_anim_parm(p->model_inst, a, 6, anim->ease_in_time);
			skmod_set_anim_parm(p->model_inst, a, 7, anim->ease_out);
			skmod_set_anim_parm(p->model_inst, a, 8, anim->ease_out_time);
			skmod_set_anim_parm(p->model_inst, a, 4, (anim->priority < p->field_d88 ? 0.5f : 1.0f) * anim->weight);
			skmod_set_anim_parm(p->model_inst, a, 3, 1.0);
			p->field_c94[free_slot] = a;
			p->field_cc4[free_slot] = anim->special;
			return true;
		}
	}
	return false;
}

bool player_state_t::start_additive(actor_player_e *p, anim_desc_t *anim, int slot)
{
	bool result = false;
	if (!anim->class_name[0] || !p->field_df0 || stricmp(anim->class_name, p->field_df0->name) == 0) {
		if (anim->anim) {
			p->field_c60[slot] = skmod_add_animation(p->model_inst, anim->anim);
			if (p->field_c60[slot]) {
				skmod_anim_priority(p->model_inst, p->field_c60[slot], anim->priority);
				skmod_set_anim_parm(p->model_inst, p->field_c60[slot], 2, anim->speed);
				skmod_set_anim_parm(p->model_inst, p->field_c60[slot], 4, anim->weight);
				skmod_set_anim_parm(p->model_inst, p->field_c60[slot], 6, anim->ease_in_time);
				skmod_set_anim_parm(p->model_inst, p->field_c60[slot], 5, anim->ease_in);
				skmod_set_anim_parm(p->model_inst, p->field_c60[slot], 8, anim->ease_out_time);
				skmod_set_anim_parm(p->model_inst, p->field_c60[slot], 7, anim->ease_out);
				skmod_set_anim_parm(p->model_inst, p->field_c60[slot], 3, anim->loop);
				result = true;
			}
		}
	}
	return result;
}

bool player_state_t::start_pain(actor_player_e *p, anim_desc_t *anim, int slot)
{
	bool result = false;
	if (!anim->class_name[0] || !p->field_df0 || stricmp(anim->class_name, p->field_df0->name) == 0) {
		if (anim->anim) {
			p->field_d90[slot] = skmod_add_animation(p->model_inst, anim->anim);
			if (p->field_d90[slot]) {
				skmod_anim_priority(p->model_inst, p->field_d90[slot], anim->priority);
				skmod_set_anim_parm(p->model_inst, p->field_d90[slot], 2, anim->speed);
				skmod_set_anim_parm(p->model_inst, p->field_d90[slot], 4, anim->weight);
				skmod_set_anim_parm(p->model_inst, p->field_d90[slot], 6, anim->ease_in_time);
				skmod_set_anim_parm(p->model_inst, p->field_d90[slot], 5, anim->ease_in);
				skmod_set_anim_parm(p->model_inst, p->field_d90[slot], 8, anim->ease_out_time);
				skmod_set_anim_parm(p->model_inst, p->field_d90[slot], 7, anim->ease_out);
				skmod_set_anim_parm(p->model_inst, p->field_d90[slot], 3, anim->loop);
				result = true;
			}
		}
	}
	return result;
}

void player_state_t::vf_17(actor_player_e *p)
{
	skmod_anim_t **anims[2] = { p->field_d24, p->field_c94 };
	const char **names[2] = { p->field_d54, p->field_cc4 };
	if (!p || !p->model_inst)
		return;
	if (p->server && game_module->game->field_534 == 0xff) {
		vec3_t line[2];	// view direction in the plane of the ground
		line[0].set(0.0f, 0.0f, 0.0f);
		line[1].set(0.0f, 0.0f, 1.0f);
		p->mass.axial.matrix.mult_point(&line[0], line[0]);
		p->mass.axial.matrix.mult_point(&line[1], line[1]);
		get_plane_normal_point(line[0], p->ground_plane, &line[0], 0);
		get_plane_normal_point(line[1], p->ground_plane, &line[1], 0);
		line[0] = line[1] - line[0];
		p->mass.axial.inverse.mult_vector(&line[0], line[0]);
		cartes_2_ypr(&line[0], line[0]);
		line[0][0] = fmod(line[0][0], 360.0);
		if (line[0][0] > 180.0f)
			line[0][0] -= 360.0f;
		if (line[0][0] < -180.0f)
			line[0][0] += 360.0f;
		line[0][0] = V_MAX(-40.0f, V_MIN(40.0f, line[0][0]));
		p->field_1108 = line[0][0];
		float down = 0.0f;
		float up = 0.0f;
		float slope = (float)fabs(line[0][0]) * 0.025f;
		float front = 1.0f - slope;
		if (line[0][0] > 0.0f)
			up = slope;
		else if (line[0][0] < 0.0f)
			down = slope;
		p->field_1104 = sub_89320(p, p->field_1104, front, 5.0f);
		p->field_10fc = sub_89320(p, p->field_10fc, up, 5.0f);
		p->field_1100 = sub_89320(p, p->field_1100, down, 5.0f);
	} else {
		p->field_1104 = 1.0f;
		p->field_10fc = 0.0f;
		p->field_1100 = 0.0f;
	}
	for (int j = 0; j < 2; j++) {
		for (int i = 0; anims[j][i] && i < 12; i++) {
			double fade = ((float)skmod_get_time() - (float)skmod_get_anim_parm(p->model_inst, anims[j][i], 0)) * 10.0f;
			float amount = V_MAX(0.0f, V_MIN(1.0f, fade));
			if (names[j][i][0] == 'f') {
				float weight = skmod_get_anim_parm(p->model_inst, anims[j][i], 4);
				float wanted = amount * p->field_1104;
				if (weight != wanted)
					skmod_set_anim_parm(p->model_inst, anims[j][i], 4, wanted);
			} else if (names[j][i][0] == 'u') {
				float weight = skmod_get_anim_parm(p->model_inst, anims[j][i], 4);
				float wanted = amount * p->field_10fc;
				if (weight != wanted)
					skmod_set_anim_parm(p->model_inst, anims[j][i], 4, wanted);
			} else if (names[j][i][0] == 'd') {
				float weight = skmod_get_anim_parm(p->model_inst, anims[j][i], 4);
				float wanted = amount * p->field_1100;
				if (weight != wanted)
					skmod_set_anim_parm(p->model_inst, anims[j][i], 4, wanted);
			}
		}
	}
}

float player_state_t::sub_89160(skmod_model_t *model, skmod_anim_t **anims)
{
	float left = 0.0f;
	for (int i = 0; anims[i] && i < 12; i++) {
		if (skmod_get_anim_parm(model, anims[i], 3) != loop_forever && !skmod_anim_finished(model, anims[i]))
			left = V_MAX(left, (float)skmod_get_anim_parm(model, anims[i], 1) - (float)skmod_get_time());
	}
	return left;
}

object_e *player_state_t::sub_89230(actor_player_e *p, float range, int type_user)
{
	float range2 = range * range;
	float best = 99999.0f;
	object_e *found = 0;
	spawn_search("s=%d?t=%d?g=%d", p->sid, 2, type_user);
	for (object_e *e = (object_e *)spawn_search_get(); e; e = (object_e *)spawn_search_get()) {
		if (((e->type_user & 0x20) && ((class_12b838 *)e)->health > 0.0f) || !(e->type_user & 0x20)) {
			float dist = (e->get_world_pos() - p->get_world_pos()).length_squared();
			if (dist <= range2) {
				dist = sqrt(dist);
				if (dist < best) {
					best = dist;
					found = e;
				}
			}
		}
	}
	spawn_search_stop();
	return found;
}

float player_state_t::sub_89320(actor_player_e *p, float value, float target, float rate)
{
	double dt = p->server->loc_tdelta;
	if (value > target) {
		dt *= rate;
		if (value - target <= dt)
			return target;
		return value - dt;
	} else if (value < target) {
		dt *= rate;
		if (target - value <= dt)
			return target;
		return value + dt;
	}
	return target;
}

bool player_state_t::sub_89390(actor_player_e *p)
{
	bool result = true;
	tmatcher_t match;
	vec3_t from(0.0f, 0.0f, 0.0f);
	vec3_t to(0.0f, 0.0f, edge_reach * p->mass.dimensions[2]);
	vec3_t size;
	p->mass.axial.matrix.mult_point(&from, from);
	p->mass.axial.matrix.mult_point(&to, to);
	size = p->mass.dimensions;
	float height = p->mass.dimensions[1];
	size[1] = height - p->mass.stair_height * 2.0f;
	match.reset_rules(false);
	match.deny_superset(0x100, 0x10000, false);
	match.deny_superset(0x100, 0x20000, false);
	match.deny_superset(0x100, 0x400, false);
	match.accept_superset(0x100, 0, true);
	if (phys_bound_test(p->server, from, to, size, &match, &match))
		result = false;
	return result;
}

bool player_state_t::sub_89510(actor_player_e *p, monkey_bar_e *bar, vec3_t *pos)
{
	float dt = p->server->loc_tdelta;
	float reach = p->mass.dimensions[1] * 1.35f;
	float move = bar->velocity.length() * dt;
	if (p->vf_100()[1] >= 0.0f)
		return false;
	vec3_t velocity, ends[2], dir[2];
	velocity = p->vf_100();
	bar->vf_94(&ends[0], &ends[1]);
	bar->vf_95(&dir[0], &dir[1]);
	vec3_t line[2], center[2], near_pos[2], top[2], curve[2][2];
	line[0].set(ends[0][0], 0.0f, ends[0][2]);
	line[1].set(ends[1][0], 0.0f, ends[1][2]);
	center[0] = p->get_world_pos();
	center[1] = p->get_world_pos() + velocity * dt;
	center[1][1] = 0.0f;
	center[0][1] = 0.0f;
	get_line_point_squaredist(line[0], line[1], center[0], &near_pos[0]);
	if (get_line_point_squaredist(line[0], line[1], center[1], &near_pos[1]) - move * move <= 1024.0f && point_on_line_xz(line[0], line[1], near_pos[1]) == 2) {
		float t[2];
		t[0] = (near_pos[0] - line[0]).length() / (line[0] - line[1]).length();
		t[1] = (near_pos[1] - line[0]).length() / (line[0] - line[1]).length();
		line[0].set(0.0f, ends[0][1], 0.0f);
		line[1].set(0.0f, ends[1][1], 0.0f);
		top[0] = p->get_world_pos() + vec3_t(0.0f, move + reach, 0.0f);
		top[1] = p->get_world_pos() + vec3_t(0.0f, dt * p->mass.position_velocity[1] + reach - move, 0.0f);
		top[1][0] = top[1][2] = 0.0f;
		top[0][0] = top[0][2] = 0.0f;
		smooth_curve(ends[0], dir[0], ends[1], dir[1], t[0], &curve[0][0], &curve[0][1]);
		smooth_curve(ends[0], dir[0], ends[1], dir[1], t[1], &curve[1][0], &curve[1][1]);
		if ((top[0][1] >= curve[0][0][1] && top[1][1] <= curve[0][0][1]) || (top[0][1] >= curve[1][0][1] && top[1][1] <= curve[1][0][1])) {
			if (pos)
				*pos = vec3_t(p->get_world_pos()[0], curve[0][0][1], p->get_world_pos()[2]) + vec3_t(0.0f, -reach, 0.0f);
			return true;
		}
	}
	return false;
}

bool player_state_t::sub_89a40(actor_player_e *p, vec3_t *pos, object_e **edge)
{
	float dt = p->server->loc_tdelta;
	tmatcher_t match;
	if ((p->field_b7c == 3 || p->field_b7c == 14) && !((float)p->server->loc_time - p->field_ea8 < 0.2f) && p->mass.position_velocity[1] < 0.0f) {
		vec3_t line[3], hit, place, size;
		float space[2];
		p->update_transforms();
		match.reset_rules(true);
		match.inherit(&p->mass.stop_matcher);
		match.deny_superset(0x100, 0x10000, false);
		match.deny_superset(0x100, 0x20000, false);
		match.deny_superset(0x200000, 0x400, false);
		match.deny_superset(2, 0x20, false);
		match.deny_ptr(p);
		float angle = (45.0 - fmod(p->mass.c_rotation[1], 90.0));
		double diagonal = sqrt(p->mass.dimensions[2] * p->mass.dimensions[2] + p->mass.dimensions[2] * p->mass.dimensions[2]);
		float radius = cos(angle * (3.14159265f / 180.0)) * diagonal;
		line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, 0.0f);
		line[1] = line[0] + vec3_t(0.0f, 0.0f, radius * 2.0f);
		p->mass.axial.matrix.mult_point(&line[0], line[0]);
		p->mass.axial.matrix.mult_point(&line[1], line[1]);
		colldesc_t *desc = phys_ray_test(p->server, line[0], line[1], &match, &match);
		if (!desc)
			space[0] = radius;
		else
			space[0] = (desc->local_pos - line[0]).length() - radius;
		line[0] = vec3_t(0.0f, 0.0f, 0.0f);
		line[1] = line[0] + vec3_t(0.0f, 0.0f, radius);
		p->mass.axial.matrix.mult_point(&line[0], line[0]);
		p->mass.axial.matrix.mult_point(&line[1], line[1]);
		desc = phys_bound_test(p->server, line[0], line[1], p->mass.dimensions, &match, &match);
		if (desc) {
			hit = desc->local_pos;
			space[1] = (hit - line[0]).length();
			if (space[0] - space[1] >= edge_reach_far * radius - 0.1f) {
				{
				float reach = (edge_reach * radius) + radius + 0.1f;
				line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, reach);
				line[1] = line[0] + vec3_t(0.0f, V_MIN(-8.0f, (dt * p->mass.position_velocity[1]) * 1.01f - 0.1f), 0.0f);
				}
				p->mass.axial.matrix.mult_point(&line[0], line[0]);
				p->mass.axial.matrix.mult_point(&line[1], line[1]);
				desc = phys_ray_test(p->server, line[0], line[1], &match, &match);
				if (!desc) {
					{
					float reach = (edge_reach_far * radius) + radius - 0.1f;
					line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, reach);
					line[1] = line[0] + vec3_t(0.0f, V_MIN(-8.0f, (dt * p->mass.position_velocity[1]) * 1.01f - 0.1f), 0.0f);
					}
					p->mass.axial.matrix.mult_point(&line[0], line[0]);
					p->mass.axial.matrix.mult_point(&line[1], line[1]);
					desc = phys_ray_test(p->server, line[0], line[1], &match, &match);
				}
				if (!desc) {
					{
					line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, (radius + 1.0f));
					line[1] = line[0] + vec3_t(0.0f, V_MIN(-8.0f, (dt * p->mass.position_velocity[1]) * 1.01f - 0.1f), 0.0f);
					}
					p->mass.axial.matrix.mult_point(&line[0], line[0]);
					p->mass.axial.matrix.mult_point(&line[1], line[1]);
					desc = phys_ray_test(p->server, line[0], line[1], &match, &match);
				}
				if (desc) {
					object_e *object = (object_e *)desc->entity;
					place = vec3_t(0.0f, desc->local_pos[1] - p->mass.dimensions[1], 0.0f);
					vec3_t delta;
					delta = hit - p->mass.r_position;
					hit = delta;
					hit[1] = 0.0f;
					float dist = (float)sqrt(hit[0] * hit[0] + hit[2] * hit[2]);
					hit.normalize();
					hit *= dist - 0.01f;
					place += hit;
					place[0] += p->mass.r_position[0];
					place[2] += p->mass.r_position[2];
					line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, (float)(radius + 0.1f));
					line[1] = line[0] + vec3_t(0.0f, p->mass.dimensions[1] * 2.0f, 0.0f);
					matrix_t m;
					m.unify();
					m.translate(place);
					m.rotate(p->mass.c_rotation);
					m.mult_point(&line[0], line[0]);
					m.mult_point(&line[1], line[1]);
					if (!phys_ray_test(p->server, line[0], line[1], &match, &match)) {
						line[0][1] = p->get_world_pos()[1];
						line[1] = place - vec3_t(0.0f, p->mass.dimensions[1] * 1.25f, 0.0f);
						size = p->mass.dimensions;
						size[1] = 1.0f;
						size *= 0.999f;
						if (!phys_bound_test(p->server, place, line[1], size, &match, &match)
							&& (!object || !(object->type & 0x1000000) || !(object->type_user & 8) || !((mover_adv_e *)object)->no_grab)) {
							if (pos)
								*pos = place;
							if (edge)
								*edge = object;
							return true;
						}
					}
				}
			}
		}
	}
	return false;
}

bool player_state_t::sub_8a2b0(actor_player_e *p, unsigned int *type, unsigned int *type_user)
{
	vec3_t from, to, size;
	from = p->get_world_pos();
	to = p->get_world_pos() + vec3_t(0.0f, p->mass.dimensions[1] - 0.01f, 0.0f);
	size = p->mass.dimensions;
	size[1] = 0.01f;
	colldesc_t *desc = phys_bound_test(p->server, from, to, size, &p->mass.stop_matcher, &p->mass.stop_matcher);
	if (desc) {
		if (type)
			*type = desc->entity->type;
		if (type_user)
			*type_user = desc->entity->type_user;
		return false;
	}
	return true;
}

bool player_state_t::sub_8a390(actor_player_e *p)
{
	vec3_t from, to, size, dir, hit;
	from = p->get_world_pos() - vec3_t(0.0f, p->mass.dimensions_yred, 0.0f);
	ypr_2_cartes(&dir, p->mass.c_rotation);
	to = from + dir * 0.1f;
	size = p->mass.dimensions;
	size[1] = p->mass.dimensions[1] - p->mass.dimensions_yred;
	return phys_bound_collide(p->server, from, to, size, &hit, &p->mass.stop_matcher, &p->mass.stop_matcher) ? false : true;
}
