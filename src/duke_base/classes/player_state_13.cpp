// State 13 of the player: on the rope of the pork chopper. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_asm.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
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
		p->mass.stop_matcher.deny_ptr(p->field_bd8->field_15b8[0]);
		p->mass.stop_matcher.deny_ptr(p->field_bd8->field_15b8[1]);
		p->mass.stop_matcher.deny_ptr(p->field_bd8->field_15b8[2]);
	}
}

void player_state_13_t::leave(actor_player_e *p, int next)
{
	p->field_e90.set(0.0f, 0.0f, 0.0f);
	p->set_transforms_dirty();
	p->mass.stop_matcher.accept_ptr(p->field_bd8->field_15b8[0]);
	p->mass.stop_matcher.accept_ptr(p->field_bd8->field_15b8[1]);
	p->mass.stop_matcher.accept_ptr(p->field_bd8->field_15b8[2]);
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

// Puts the player onto the rope between the two nearest bones.
