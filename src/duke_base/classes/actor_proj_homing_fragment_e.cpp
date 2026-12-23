// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include <math.h>
#include "p3/if_rend.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_homing_fragment_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_homing_fragment = "actor_proj_homing_fragment";

static const float fragment_turn_rate = 160.0f;	// name ours

actor_proj_homing_fragment_e::actor_proj_homing_fragment_e()
{
	engine_sound = 0;
	time_left = 3.0f;
	trace_offset.set(0.0f, 0.0f, 0.0f);
	type_user |= 0x400000;
}

actor_proj_homing_fragment_e::~actor_proj_homing_fragment_e()
{
}

void actor_proj_homing_fragment_e::init()
{
	actor_proj_prpg_e::init();
	vf_98(vec3_t(5.0f, 5.0f, 5.0f));
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x400000, false);
	mass.stop_matcher.deny_superset(2, 0x400000, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	engine_sound = snd_new("sounds/e03/monst/rat_bomb_jet.ogg", 5, server);
}

// Another projectile does not destroy it.
void actor_proj_homing_fragment_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (type == 3)
		return;
	if (source && (source->type & 2) && (source->type_user & 0x400000))
		return;
	vf_136(get_world_pos());
}

// Flies to the player; the turn costs speed, and a slow fragment explodes.
void actor_proj_homing_fragment_e::c_handler()
{
	float dt = (float)server->loc_tdelta;
	actor_proj_prpg_e::c_handler();
	if (engine_sound) {
		snd_position(engine_sound, get_world_pos());
		if (!snd_playing(engine_sound))
			snd_play(engine_sound);
	}
	vec3_t target, velocity;
	vec3_t offset(0.0f, 0.0f, 0.0f);
	if (game_module->sub_e7060(server))
		target = game_module->sub_e7060(server)->get_world_pos();
	vec3_t dir = target - get_world_pos();
	sub_42cc0(mass.position_velocity, dir, fragment_turn_rate, dt);
	velocity = mass.position_velocity;
	velocity.normalize();
	mass.position_velocity -= velocity * 100.0f * (float)server->loc_tdelta;
	if (!exploded && (float)sqrt(mass.position_velocity.length_squared()) < 50.0f)
		vf_136(mass.r_position);
	mass.c_rotation = mass.position_velocity;
	mass.c_rotation.normalize();
	cartes_2_ypr(&mass.c_rotation, mass.c_rotation);
	set_transforms_dirty();
}

// Turns a velocity toward a direction by at most rate degrees per second.
void actor_proj_homing_fragment_e::sub_42cc0(vec3_t &velocity, const vec3_t &direction, float rate, float dt)
{
	vec3_t turn(0.0f, 0.0f, 0.0f);
	vec3_t rotation;
	rate *= dt;
	cartes_2_ypr(&rotation, velocity);
	rotation.negate();
	vec3_t to;
	to = direction;
	to.rotate_delta(rotation);
	cartes_2_ypr(&to, to);
	sub_491c0(to);
	if (to[0] < 0.0f)
		turn[0] = V_MAX(to[0], -rate);
	else
		turn[0] = V_MIN(to[0], rate);
	if (to[1] < 0.0f)
		turn[1] = V_MAX(to[1], -rate);
	else
		turn[1] = V_MIN(to[1], rate);
	velocity.rotate_delta(turn);
}

void actor_proj_homing_fragment_e::store_user_state(void *file)
{
	int version = 1;
	actor_proj_prpg_e::store_user_state(file);
	vfs_write(file, &version, 4);
}

void actor_proj_homing_fragment_e::restore_user_state(void *file)
{
	actor_proj_prpg_e::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
}

void actor_proj_homing_fragment_e::destroy()
{
	actor_proj_prpg_e::destroy();
	if (engine_sound) {
		snd_delete(engine_sound);
	}
	engine_sound = 0;
}

void actor_proj_homing_fragment_e::draw(const vec3_t &camera)
{
	actor_proj_prpg_e::draw(camera);
	if (game_module->sub_e6eb0()) {
		matrix_t m;
		m.unify();
		m.translate(get_world_pos());
		rend_set_projection_type((projection_mode_t)1);
		rend_push_mult(&m, &m);
		rend_line_plain(0xffffff, vec3_t(0.0f, 0.0f, 0.0f), mass.position_velocity);
		rend_pop();
	}
}

void actor_proj_homing_fragment_e::sub_491c0(vec3_t &ypr)
{
	ypr[0] = (float)fmod(ypr[0], 360.0f);
	ypr[1] = (float)fmod(ypr[1], 360.0f);
	if (ypr[0] < 0.0f)
		ypr[0] += 360.0f;
	if (ypr[1] < 0.0f)
		ypr[1] += 360.0f;
	if (ypr[0] > 180.0f)
		ypr[0] -= 360.0f;
	if (ypr[1] > 180.0f)
		ypr[1] -= 360.0f;
}
