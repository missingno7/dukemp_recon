// State 12 of the player: jetpack. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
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
		jetpack->sub_6d6b0();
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
