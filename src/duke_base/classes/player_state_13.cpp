// State 13 of the player: on the rope of the pork chopper. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_asm.h"
#include "p3/p3_defs.h"
#include "game/gen/boss_porkchopper_child_e.h"
#include "p3/p3_system.h"
#include "game/point_dist.h"
#include "game/api.h"
#include "game/game_process.h"
#include "game/game_types.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/game_module_t.h"
#include <stdlib.h>
#include <string.h>

void player_state_13_t::enter(actor_player_e *p, int previous)
{
	memset(points, 0, sizeof(points));
	memset(old_points, 0, sizeof(old_points));
	p->sub_77800(true);
	p->field_b1c = false;
	p->field_b20 = 0;
	p->gravity_disabled = true;
	p->mass.c_rotation.set(0.0f, 0.0f, 0.0f);
	p->field_e90.set(0.0f, 90.0f, 0.0f);
	p->set_transforms_dirty();
	old_nearest[0] = -1;
	old_nearest[1] = -1;
	nearest[0] = -1;
	nearest[1] = -1;
	if (p->field_bd8) {
		p->field_bd8->possess(p);
		sub_80bd0(p);
		p->mass.r_position = points[p->field_bd8->seat_count - 1];
		p->mass.c_rotation.set(0.0f, 0.0f, 0.0f);
		p->set_transforms_dirty();
		p->mass.stop_matcher.deny_ptr(p->field_bd8->vulcan);
		p->mass.stop_matcher.deny_ptr(p->field_bd8->wing);
		p->mass.stop_matcher.deny_ptr(p->field_bd8->engine);
	}
}

void player_state_13_t::leave(actor_player_e *p, int next)
{
	p->field_e90.set(0.0f, 0.0f, 0.0f);
	p->set_transforms_dirty();
	p->mass.stop_matcher.accept_ptr(p->field_bd8->vulcan);
	p->mass.stop_matcher.accept_ptr(p->field_bd8->wing);
	p->mass.stop_matcher.accept_ptr(p->field_bd8->engine);
	p->field_bd8->drop(p);
	p->field_bd8->mass.axial.matrix.mult_point(&p->mass.r_position);
	ypr_2_cartes(&p->mass.c_rotation, p->mass.c_rotation);
	p->field_bd8->mass.axial.matrix.mult_vector(&p->mass.c_rotation);
	cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
	p->field_bd8 = 0;
}

void player_state_13_t::sub_80bd0(actor_player_e *p)
{
	memcpy(old_points, points, sizeof(points));
	if (p && p->field_bd8) {
		for (int i = 0; i < __min(32, p->field_bd8->seat_count); i++) {
			matrix_t m;
			skmod_get_bone_transform(p->field_bd8->model_inst, p->field_bd8->seat_bones[i], &m);
			points[i].set(0.0f, 0.0f, 0.0f);
			m.mult_point(&points[i]);
		}
	}
}

void player_state_13_t::think(actor_player_e *p)
{
	float dist[2] = { 9999.0f, 9999.0f };
	boss_porkchopper_e *boss = p->field_bd8;
	p->set_height_scale(1.0f);
	if (!boss)
		return;
	if (!p->field_a14 && boss->health > 0.0f) {
		game_base_proc_t *game = game_module->game;
		game->sub_e55d0(boss);
	} else if (boss->health < 0.0f)
		p->field_ec0 = true;
	sub_80bd0(p);
	old_nearest[0] = nearest[0];
	old_nearest[1] = nearest[1];
	for (int i = 1; i < __min(32, boss->seat_count); i++) {
		float d = (points[i] - p->mass.r_position).length();
		int k = -1;
		for (int j = 0; j < 2 && k == -1; j++) {
			if (nearest[j] == -1)
				k = j;
			else if (d < dist[j])
				if (dist[1 - j] > dist[j])
					k = 1 - j;
				else
					k = j;
		}
		if (k != -1) {
			dist[k] = d;
			nearest[k] = i;
		}
	}
	if (nearest[0] > nearest[1]) {
		int n = nearest[0];
		nearest[0] = nearest[1];
		nearest[1] = n;
	}
	if (nearest[0] > 0)
		dir1 = points[nearest[0] - 1] - points[nearest[0]];
	else
		dir1 = points[nearest[0]] - points[nearest[1]];
	dir2 = points[nearest[0]] - points[nearest[1]];
	dir1.normalize();
	dir2.normalize();
	vf_16(p);
	sub_81610(p);
}

void player_state_13_t::physics(actor_player_e *p)
{
}

void player_state_13_t::get_fire_origin(actor_player_e *p, vec3_t *pos)
{
	matrix_t m;
	vec3_t v;
	bool flat = false;
	int bone = skmod_get_bone_index(p->model_inst, "Bip01 Head");
	skmod_get_bone_transform(p->model_inst, bone, &m);
	v.set(0.0f, 0.0f, 1.0f);
	m.mult_vector(&v);
	if (v[1] > 0.5f)
		flat = true;
	if (p->field_c10 == 4)
		pos->set(0.0f, -(p->mass.dimensions[1] * 0.25f), 0.0f);
	else
		pos->set(0.0f, p->mass.dimensions[1] * 0.5f, 0.0f);
	if (flat)
		*pos += vec3_t(0.0f, p->mass.dimensions[2] * 0.5f, 0.0f);
	else
		*pos += vec3_t(0.0f, 0.0f, p->mass.dimensions[2]);
	p->mass.axial.matrix.mult_point(pos);
	*pos += p->vf_100() * p->server->loc_tdelta;
}

void player_state_13_t::get_fire_dir(actor_player_e *p, vec3_t *dir)
{
	ypr_2_cartes(dir, p->mass.c_rotation);
	if (p->field_bd8)
		p->field_bd8->mass.axial.matrix.mult_vector(dir);
}

void player_state_13_t::vf_16(actor_player_e *p)
{
	bool can_move = true;
	int anim = 9;
	vec3_t move(0.0f, 0.0f, 0.0f);
	double dt = p->server->loc_tdelta;
	unsigned int input = p->field_e00;
	vec3_t hit;
	p->sub_77620(1);
	move.set(0.0f, 0.0f, 0.0f);
	if (!p->field_a14 && (input & PI_UP) && !(input & PI_DOWN)) {
		ypr_2_cartes(&move, p->mass.c_rotation);
		move.rotate_delta(vec3_t(90.0f, 0.0f, 0.0f));
		anim = 10;
		if (nearest[0] == 1) {
			vec3_t to = move + p->mass.r_position;
			project_point_on_line(points[1], points[nearest[1]], to, &hit);
			can_move = point_on_line_zy(points[nearest[0]], points[nearest[1]], hit) == 2;
		}
	} else if (!p->field_a14 && !(input & PI_UP) && (input & PI_DOWN)) {
		ypr_2_cartes(&move, p->mass.c_rotation);
		move.rotate_delta(vec3_t(-90.0f, 0.0f, 0.0f));
		anim = 11;
		if (nearest[1] == p->field_bd8->seat_count - 1) {
			vec3_t to = move + p->mass.r_position;
			project_point_on_line(points[nearest[0]], points[nearest[1]], to, &hit);
			can_move = point_on_line_zy(points[nearest[0]], points[nearest[1]], hit) == 2;
		}
	}
	move *= p->sub_775b0(0) * 0.5f;
	move *= V_MIN(0.1f, dt);
	if (move.length_squared() > 0.0001 && can_move)
		p->move_along_ground(move);
	else
		anim = 9;
	if ((input & PI_LEFT) && !(input & PI_RIGHT)) {
		p->mass.c_rotation.set(0.0f, 180.0f, 0.0f);
		p->field_e90.set(0.0f, -90.0f, 0.0f);
		p->set_transforms_dirty();
	} else if (!(input & PI_LEFT) && (input & PI_RIGHT)) {
		p->mass.c_rotation.set(0.0f, 0.0f, 0.0f);
		p->field_e90.set(0.0f, 90.0f, 0.0f);
		p->set_transforms_dirty();
	}
	if (p->field_df0) {
		p->field_df0->command &= ~WPF_FIRE;
		bool fire = (input & PI_FIRE) != 0;
		if (p->field_df0->weapon == 1)
			fire |= (input & PI_FIRE2) != 0;
		if (fire && !p->field_a14 && !p->field_df4 && anim == 9)
			p->field_df0->command |= WPF_FIRE;
	}
	p->sub_77610(anim);
}

void player_state_13_t::camera(actor_player_e *p, camera_shot_t *shot)
{
	matrix_t m;
	skmod_get_bone_transform(p->field_bd8->model_inst, p->field_bd8->seat_bones[1], &m);
	m.mult_point(&shot->rotation, vec3_t(0.0f, 0.0f, 0.0f));
	shot->position.set(1200.0f, 0.0f, 0.0f);
	shot->rotation.rotate(p->field_bd8->mass.c_rotation);
	shot->rotation += p->field_bd8->mass.r_position;
	shot->position.rotate(p->field_bd8->mass.c_rotation);
	shot->position += p->field_bd8->mass.r_position;
}

void player_state_13_t::sub_81610(actor_player_e *p)
{
	vec3_t pos, hit, rotation;
	if (old_points[0].length_squared() > 0.0001 && old_nearest[0] != -1) {
		vec3_t a = points[old_nearest[0]] - old_points[old_nearest[0]];
		vec3_t b = points[old_nearest[1]] - old_points[old_nearest[1]];
		pos = (a + b) * 0.5f + p->mass.r_position;
	} else {
		pos = p->mass.r_position;
	}
	project_point_on_line(points[nearest[0]], points[nearest[1]], pos, &hit);
	hit[1] = V_MAX(hit[1], V_MIN(points[nearest[0]][1], points[nearest[1]][1]));
	hit[1] = V_MIN(hit[1], V_MAX(points[nearest[0]][1], points[nearest[1]][1]));
	float distance = point_dist(points[nearest[0]], hit);
	float length = point_dist(points[nearest[0]], points[nearest[1]]);
	rotation.lerp(dir1, dir2, distance / length);
	rotation.rotate(vec3_t(90.0f, 0.0f, 0.0f));
	cartes_2_ypr(&rotation, rotation);
	if (p->mass.c_rotation[1] > 0.0f)
		p->mass.c_rotation[0] = rotation[0];
	else
		p->mass.c_rotation[0] = -rotation[0];
	hit[0] = hit[0] + p->mass.dimensions[2] + 14.0f;
	p->set_delta(hit - p->mass.r_position);
	p->set_transforms_dirty();
}

// Puts the player onto the rope between the two nearest bones.
