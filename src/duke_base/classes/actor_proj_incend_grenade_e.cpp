// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_incend_grenade_e.h"
#include "game/gen/actor_groundfire_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/barrel_e.h"
#include "game/gen/crate_e.h"
#include "game/api.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"

const char *classname_actor_proj_incend_grenade = "actor_proj_incend_grenade";

#include "game/gravity.h"	// here: its variables stand behind the class name in the original (0x15e94c)

actor_proj_incend_grenade_e::actor_proj_incend_grenade_e()
{
	gravity_disabled = false;
	bounced = false;
	field_c04 = false;
	field_c14 = true;
	rest_rotation.set(0.0f, 0.0f, 0.0f);
	field_c18 = 0.5f;
	field_c1c = 0.4f;
	spin.set(0.0f, 0.0f, 0.0f);
	burn_point.set(0.0f, 0.0f, 0.0f);
	type_user |= 0x400000;
	field_c30.set(0.0f, 360.0f, 0.0f);
	damage_radius = 150.0f;
	first_velocity.set(0.0f, 0.0f, 0.0f);
	bounce_sound = 0;
	explode_sound = 0;
}

actor_proj_incend_grenade_e::~actor_proj_incend_grenade_e()
{
}

void actor_proj_incend_grenade_e::destroy()
{
	class_12da78::destroy();
	if (bounce_sound) {
		snd_delete(bounce_sound);
	}
	if (explode_sound) {
		snd_delete(explode_sound);
	}
	bounce_sound = 0;
}

void actor_proj_incend_grenade_e::init()
{
	class_12da78::init();
	state = 0;
	field_bd8 = 0;
	vf_98(vec3_t(5.0f, 5.0f, 5.0f));
	damage = 50.0f;
	explode_time = (float)server->loc_time + 3.0f;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.accept_superset(2, 0x400000, true);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	mass.stop_matcher.deny_superset(2, 0x2000, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.accept_superset(2, 0x400000, true);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	bounce_sound = snd_new("sounds/e01/weap/pipe_hit.ogg", 1, server);
	explode_sound = snd_new("sounds/e03/monst/ratbomb1.ogg", 0, server);
	entity_t *fire = srv_spawn_entity(server, classname_actor_groundfire, 0);
	if (fire) {
		fire->init();
		srv_kill(server, fire);
	}
}

void actor_proj_incend_grenade_e::c_handler()
{
	class_12da78::c_handler();
	if (!state && get_time() > explode_time)
		state = 1;
	if (!state && mass.position_velocity.length_squared() > 0.001f) {
		spin += vec3_t(1.0f, 1.0f, 1.0f) * ((float)server->loc_tdelta * 360.0f);
	}
	if (!state && first_velocity.length_squared() < 0.001f) {
		first_velocity = mass.position_velocity;
		first_velocity[1] = 0.0f;
		first_velocity.normalize();
	}
	if (state == 1) {
		vf_136(-1);
		state = 2;
		return;
	}
	if (state == 2 && explode_sound && !snd_playing(explode_sound) && !replicated)
		srv_kill(server, this);
}

void actor_proj_incend_grenade_e::vf_136(int amount)
{
	if (!pending_signal) {
		vec3_t dir;
		ypr_2_cartes(&dir, mass.c_rotation);
		dir[1] = 0.0f;
		if (amount >= 0)
			damage = (float)amount;
		entity_t *entity = srv_spawn_entity(server, classname_actor_groundfire, 0);
		if (entity) {
			entity->init();
			if (entity->get_classname() == classname_actor_groundfire) {
				actor_groundfire_e *fire = (actor_groundfire_e *)entity;
				fire->damage = damage;
				if (fire->damage < 1.0f)
					fire->damage = 1.0f;
				fire->mass.r_position = mass.r_position;
				cartes_2_ypr(&fire->mass.c_rotation, first_velocity);
				fire->vf_131();
			}
		}
		entity = game_module->sub_e9120(server, classname_actor_debris, 0);
		if (entity) {
			if (entity->get_classname() == classname_actor_debris) {
				actor_debris_e *debris = (actor_debris_e *)entity;
				debris->sub_655b0("metal");
				debris->sub_65780("force_multiplier", 3.0f);
				debris->sub_65780("amount_min", 10.0f);
				debris->sub_65780("amount_max", 10.0f);
				debris->sub_65780("scale_min", 0.2f);
				debris->sub_65780("scale_max", 0.5f);
				debris->sub_65780("flare_deg", 30.0f);
				debris->mass.r_position = mass.r_position;
			}
			entity->init();
		}
		if (explode_sound)
			snd_play(explode_sound);
		draw_enabled = false;
	}
}

void actor_proj_incend_grenade_e::vf_137()
{
	vec3_t force(0.0f, -cvar_gravity(server->loc_time), 0.0f);
	force *= 33.3f;
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings)
		force *= settings->gravity_scale * 0.01f;
	force_insert(force, (float)server->loc_tdelta);
}

void actor_proj_incend_grenade_e::draw(const vec3_t &a1)
{
	if (state >= 2)
		draw_enabled = false;
	actor_model_e::draw(a1);
	if (game_module->sub_e6eb0()) {
		matrix_t m;
		m.unify();
		m.translate(mass.r_position);
		rend_push_mult(&m, &m);
		rend_set_projection_type((projection_mode_t)1);
		int a, b;
		vec3_t from, to, rot;
		for (a = 0; a <= 360; a += 30) {
			from.set(0.0f, 0.0f, damage_radius);
			rot.set(0.0f, (float)a, 0.0f);
			from.rotate(rot);
			for (b = 30; b <= 360; b += 30) {
				to.set(0.0f, 0.0f, damage_radius);
				rot.set((float)b, (float)a, 0.0f);
				to.rotate(rot);
				rend_line_plain(0xff00ff, to, from);
				from = to;
			}
		}
		for (a = 0; a <= 360; a += 30) {
			from.set(0.0f, 0.0f, damage_radius);
			rot.set((float)a, 0.0f, 0.0f);
			from.rotate(rot);
			for (b = 30; b <= 360; b += 30) {
				to.set(0.0f, 0.0f, damage_radius);
				rot.set((float)a, (float)b, 0.0f);
				to.rotate(rot);
				rend_line_plain(0xff00ff, to, from);
				from = to;
			}
		}
		rend_pop();
	}
}

void actor_proj_incend_grenade_e::vf_134(const vec3_t &a1)
{
	class_12d858::vf_134(a1);
	vec3_t dir = a1;
	dir.normalize();
	cartes_2_ypr(&dir, dir);
	yaw = dir[1];
}

void actor_proj_incend_grenade_e::store_user_state(void *a1)
{
	int version = 1;
	class_12d858::store_user_state(a1);
	vfs_write(a1, &version, 4);
	vfs_write(a1, &spin, sizeof(spin));
	vfs_write(a1, &field_c30, sizeof(field_c30));
	vfs_write(a1, &yaw, 4);
	vfs_write(a1, &field_c04, 1);
	vfs_write(a1, &rest_rotation, sizeof(rest_rotation));
	vfs_write(a1, &first_velocity, sizeof(first_velocity));
	vfs_write(a1, &damage, 4);
	float left = explode_time - (float)get_time();
	vfs_write(a1, &left, 4);
}

void actor_proj_incend_grenade_e::restore_user_state(void *a1)
{
	class_12d858::restore_user_state(a1);
	int version;
	vfs_read(a1, &version, 4);
	vfs_read(a1, &spin, sizeof(spin));
	vfs_read(a1, &field_c30, sizeof(field_c30));
	vfs_read(a1, &yaw, 4);
	vfs_read(a1, &field_c04, 1);
	vfs_read(a1, &rest_rotation, sizeof(rest_rotation));
	vfs_read(a1, &first_velocity, sizeof(first_velocity));
	vfs_read(a1, &damage, 4);
	float left;
	vfs_read(a1, &left, 4);
	explode_time = (float)server->loc_time + left;
}
