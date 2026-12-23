// State 12 of the player: jetpack. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_jetpack_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include <math.h>

void player_state_12_t::enter(actor_player_e *p, int previous)
{
	p->gravity_disabled = true;
	p->mass.position_velocity += p->field_e40;
	p->field_e40.set(0.0f, 0.0f, 0.0f);
	p->field_e34.set(0.0f, 0.0f, 0.0f);
	jetpack = p->field_df8;
	if (jetpack)
		jetpack->extend_rockets();
	field_8 = 0.0f;
	velocity.set(0.0f, 0.0f, 0.0f);
	bounce.set(0.0f, 0.0f, 0.0f);
	height2 = 0.0f;
}

void player_state_12_t::leave(actor_player_e *p, int next)
{
	p->gravity_disabled = false;
}

void player_state_12_t::store(actor_player_e *p, void *file)
{
}

void player_state_12_t::restore(actor_player_e *p, void *file)
{
}

void player_state_12_t::think(actor_player_e *p)
{
	if (bounce.length_squared() > 0.0001f) {
		p->mass.position_velocity = bounce;
		bounce.set(0.0f, 0.0f, 0.0f);
	}
	vf_16(p);
	p->set_height_scale(1.0f);
	if (p->field_e4c.length_squared() > 0.001f)
		p->move_along_ground(p->field_e4c * p->server->loc_tdelta);
	if ((float)p->server->loc_time >= field_8) {
		vec3_t from(0.0f, 0.0f, -35.0f);
		vec3_t to(0.0f, -100.0f, -35.0f);
		tmatcher_t matcher;
		p->mass.axial.matrix.mult_point(&to);
		p->mass.axial.matrix.mult_point(&from);
		matcher.reset_rules(false);
		matcher.accept_superset(2, 0x20, true);
		colldesc_t *hit = phys_ray_test(p->server, from, to, &matcher, &matcher);
		if (hit)
			((class_137000 *)hit->entity)->vf_102(8, 40.0f, vec3_t(0.0f, 0.0f, 0.0f), p, p);
		field_8 = (float)p->server->loc_time + 0.5f;
	}
}

void player_state_12_t::physics(actor_player_e *p)
{
	vec3_t gravity;
	game_module->sub_e7e00(p, &gravity);
	p->force_insert(gravity, p->server->loc_tdelta);
	velocity = p->mass.position_velocity;
}

// Lift that keeps the jetpack above the ground; -1: too high.

void player_state_12_t::vf_16(actor_player_e *p)
{
	vec3_t dir;
	dir[2] = dir[1] = dir[0] = 0.0f;
	float gravity = 1.0f;
	unsigned int input = p->field_e00;
	unsigned int old_input = p->field_e04;
	p->sub_77610(17);
	p->sub_77620(1);
	vec3_t view;
	dir = sub_87fd0(p, false, &view);
	vec3_t speed;
	speed = vec3_t(p->mass.position_velocity[0], 0.0f, p->mass.position_velocity[2]);
	float length = speed.length();
	ypr_2_cartes(&speed, view);
	speed *= length;
	if (jetpack)
		jetpack->thrust = 0;
	dir.normalize();
	if (dir.length_squared() > 0.001) {
		p->force_insert(dir * p->mass.weight * p->sub_775b0(17), p->get_tdelta());
		if (jetpack)
			jetpack->thrust |= 2;
		cartes_2_ypr(&p->mass.c_rotation, dir);
	} else {
		vec3_t brake(p->mass.position_velocity[0], 0.0f, p->mass.position_velocity[2]);
		if (brake.length_squared() > 2500.0f) {
			brake.negate();
			p->force_insert(brake * 0.4f * p->mass.weight, p->get_tdelta());
		}
	}
	if (game_module->sub_e7020(p->server))
		gravity = game_module->sub_e7020(p->server)->gravity_scale * 0.01f;
	if (!(input & PI_LOOK) && (input & PI_UP) && !(input & PI_DOWN)) {
		p->force_insert(vec3_t(0.0f, p->sub_775b0(16), 0.0f) * p->mass.weight * gravity, p->get_tdelta());
		if (jetpack)
			jetpack->thrust |= 1;
	} else {
		float lift = sub_82340(p);
		if (lift > -1.0f)
			p->force_insert(vec3_t(0.0f, lift, 0.0f) * gravity, p->get_tdelta());
		else
			p->force_insert(vec3_t(0.0f, p->sub_775b0(15), 0.0f) * p->mass.weight * gravity, p->get_tdelta());
	}
	if (p->field_df0) {
		p->field_df0->command &= ~WPF_FIRE;
		bool fire = (input & PI_FIRE) != 0;
		if (p->field_df0->weapon == 1)
			fire |= (input & PI_FIRE2) != 0;
		if (fire && !p->field_df4)
			p->field_df0->command |= WPF_FIRE;
	}
	vec3_t part[2];
	part[0].set(p->mass.position_velocity[0], 0.0f, p->mass.position_velocity[2]);
	part[1].set(0.0f, p->mass.position_velocity[1], 0.0f);
	for (int i = 0; i < 2; i++) {
		float limit = p->sub_775b0(18);
		if (part[i].length() >= limit) {
			part[i].normalize();
			part[i] *= p->sub_775b0(18);
		}
	}
	p->mass.position_velocity.set(part[0][0], part[1][1], part[0][2]);
	if (fabs(part[1][1]) >= p->sub_775b0(18) * 0.95f)
		p->field_1118->add(p, p->mass.position_velocity[1] * 0.8f);
	if ((input & PI_JUMP) && !(old_input & PI_JUMP)) {
		p->field_111c->power[0] = 0.0f;
		p->sub_775d0(3);
	}
}

float player_state_12_t::sub_82340(actor_player_e *p)
{
	float lift = -1.0f;
	vec3_t pos = p->get_world_pos();
	vec3_t from, to;
	from = pos;
	to = pos;
	vec3_t end;
	if (p->mass.position_velocity[1] < 0.0f) {
		float fall = fabs(p->mass.position_velocity[1]);
		to[1] = pos[1] - V_MAX(p->mass.dimensions[1], fall);
	} else {
		to[1] = pos[1] - p->mass.dimensions[1];
	}
	height2 = 99999.0f;
	colldesc_t *hit = phys_ray_test(p->server, from, to - vec3_t(0.0f, 100.0f, 0.0f), &p->mass.stop_matcher, &p->mass.stop_matcher);
	if (hit)
		height2 = (hit->local_pos - p->get_world_pos()).length_squared();
	hit = phys_bound_test(p->server, from, to, p->mass.dimensions, &p->mass.stop_matcher, &p->mass.stop_matcher);
	if (hit) {
		if ((hit->local_pos - p->get_world_pos()).length_squared() < 2500.0f)
			lift = p->sub_775b0(15) * p->mass.weight * 1.5f;
		else
			lift = p->sub_775b0(15) * p->mass.weight * 2.0f;
		to = pos + vec3_t(0.0f, p->mass.dimensions[1], 0.0f);
		if (phys_bound_collide(p->server, from, to, p->mass.dimensions, &end, &p->mass.stop_matcher, &p->mass.stop_matcher))
			return lift * 0.745f;
	}
	return lift;
}

void player_state_12_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (desc->entity->type & 0x100) {
		vec3_t normal(desc->plane[0], desc->plane[1], desc->plane[2]);
		normal.normalize();
		bounce = velocity;
		bounce += normal * velocity.length() * 2.0f;
		bounce.normalize();
		bounce *= velocity.length() * 0.5f;
	}
}

float player_state_12_t::power_rate(actor_player_e *p, int power)
{
	float rate = 1.0f;
	if (power == 0 && height2 < 20000.0f)
		rate = 2.0f;
	return rate;
}
