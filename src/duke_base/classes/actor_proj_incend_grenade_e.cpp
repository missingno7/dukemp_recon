// Names: see the header.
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
#include "game/world_mesh.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "pmd/engine_inline.h"
#include <math.h>
#include "p3/if_rend.h"

const char *classname_actor_proj_incend_grenade = "actor_proj_incend_grenade";

#include "game/gravity.h"	// here: its variables stand behind the class name in the original (0x15e94c)

actor_proj_incend_grenade_e::actor_proj_incend_grenade_e()
{
	gravity_disabled = false;
	bounced = false;
	resting = false;
	falling = true;
	rest_rotation.set(0.0f, 0.0f, 0.0f);
	bounce_fast = 0.5f;
	bounce_slow = 0.4f;
	spin.set(0.0f, 0.0f, 0.0f);
	burn_point.set(0.0f, 0.0f, 0.0f);
	type_user |= 0x400000;
	spin_speed.set(0.0f, 360.0f, 0.0f);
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

void actor_proj_incend_grenade_e::touch(colldesc_t *c)
{
	if (bounced)
		return;
	class_12da78::touch(c);
	if (!mass.stop_matcher.validate(c->entity))
		return;
	vec3_t &velocity = mass.position_velocity;
	hit_velocity = velocity;
	float dt = (float)server->loc_tdelta;
	if (dt == 0.0f)
		return;
	resting = true;
	rest_rotation.set(0.0f, 0.0f, 0.0f);
	entity_t *entity = c->entity;
	vec3_t n;
	if (entity->type & 0x100) {
		vec3_t d, up;
		up.set(0.0f, 1.0f, 0.0f);
		float rate = 1.0f / dt;
		d.mulm(mass.physics_delta, rate);
		sub_398b0(c, &n);
		if (n.length_squared() < 0.5f) {
			d = get_world_pos();
			vec4_t normal;
			float dist;
			if (!find_plane(entity, &d, &normal, &dist)) {
				sub_39000(entity, 0.3f, true, false);
				return;
			}
			n.set(normal[0], normal[1], normal[2]);
			n.normalize();
			mass.r_position += n;
			falling = false;
			normal = n;
			float side = normal ^ up;
			rest_rotation = up - normal * side;
			cartes_2_ypr(&rest_rotation, rest_rotation);
			return;
		}
		float side = vec3_dot(n, up);
		rest_rotation = up - n * side;
		cartes_2_ypr(&rest_rotation, rest_rotation);
		float dot = vec3_dot(n, d * -1.0f);
		bounce_velocity = n * 2.0f * dot + d;
		float speed = bounce_velocity.length();
		if (speed > 200.0f) {
			bounce_velocity *= bounce_fast;
			resting = false;
		} else {
			bounce_velocity *= bounce_slow;
		}
		if (bounce_velocity.length() > 50.0f) {
			bounced = true;
			if (bounce_sound) {
				snd_position(bounce_sound, get_world_pos());
				snd_play(bounce_sound);
				if (speed < 200.0f) {
					snd_volume(bounce_sound, speed * 0.003f);
					burn_point = mass.r_position + vec3_t(0.0f, 50.0f, 0.0f);
				}
			}
		} else if (!state) {
			state = 1;
		}
	} else if (entity->type & 2) {
		sub_398b0(c, &n);
		if (!state && (entity->type_user & 0x100)) {
			((class_137000 *)entity)->vf_102(8, 10.0f, velocity, this, 0);
			state = 1;
			return;
		}
		if (n.length_squared() < 0.5f) {
			vec3_t pos = get_world_pos();
			vec4_t normal;
			float dist;
			if (!sub_47680(c->entity, &pos, &normal, &dist)) {
				sub_39000(c->entity, 0.3f, true, false);
				return;
			}
			n.set(normal[0], normal[1], normal[2]);
			n.normalize();
			mass.r_position += n;
			falling = false;
			return;
		}
		float rate = 1.0f / dt;
		vec3_t d = mass.physics_delta * rate;
		float dot = vec3_dot(n, d * -1.0f);
		bounce_velocity = n * 2.0f * dot + d;
		float speed = bounce_velocity.length();
		if (speed > 200.0f) {
			bounce_velocity *= bounce_fast;
			resting = false;
		} else {
			bounce_velocity *= bounce_slow;
		}
		if (bounce_velocity.length() > 50.0f)
			bounced = true;
	}
	if (!bounced) {
		falling = false;
		velocity.set(0.0f, 0.0f, 0.0f);
	}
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

// This function and the next two are the same text as in actor_proj_homing_grenade_e; the linker folded them (0x43f80, 0x44420, 0x44670).
void actor_proj_incend_grenade_e::physics()
{
	float dt = (float)server->loc_tdelta;
	if (bounced == true) {
		set_spin();
		bounced = false;
		mass.position_velocity = bounce_velocity;
	}
	if (falling == true)
		vf_137();
	falling = true;
	if (spin[0] != 0.0f) {
		spin[0] = (float)fmod(spin[0], 360.0f);
		if (spin[0] < 0.0f)
			spin[0] += 360.0f;
	}
	if (resting == true) {
		spin_speed -= spin_speed * (dt * 15.0f);
		if (spin_speed.length() < 10.0f) {
			float step = 0.0f;
			dt *= 360.0f;
			if (spin[0] >= 0.0f && spin[0] < 90.0f) {
				step = -dt;
				if (step < -spin[0])
					step = -spin[0];
			} else if (spin[0] >= 90.0f && spin[0] < 180.0f) {
				step = dt;
				if (step > 180.0f - spin[0])
					step = 180.0f - spin[0];
			} else if (spin[0] >= 180.0f && spin[0] < 270.0f) {
				step = -dt;
				if (step < -(spin[0] - 180.0f))
					step = -(spin[0] - 180.0f);
			} else if (spin[0] >= 270.0f && spin[0] < 360.0f) {
				step = dt;
				if (step > 360.0f - spin[0])
					step = 360.0f - spin[0];
			}
			spin[0] += step;
			set_transforms_dirty();
		} else {
			spin += spin_speed * dt;
			set_transforms_dirty();
		}
		mass.c_rotation = spin;
	} else {
		spin += spin_speed * dt;
		mass.c_rotation = spin;
	}
	if (resting == true) {
		if (!gravity_disabled) {
			if (rest_rotation[0] == 0.0f && rest_rotation[2] == 0.0f)
				mass.c_rotation[1] = yaw;
			else
				mass.c_rotation += rest_rotation;
		}
	} else if (!gravity_disabled) {
		mass.c_rotation[1] = yaw;
	}
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
	entity_base_t *owner_entity = sub_39920();
	if (owner_entity)
		mass.stop_matcher.deny_ptr(owner_entity);
}

void actor_proj_incend_grenade_e::set_spin()
{
	vec3_t top(0.0f, 0.0f, -2.0f);
	vec3_t from, to, hit;
	float top_dist, bottom_dist;
	mass.axial.matrix.mult_point(&top);
	vec3_t bottom;
	bottom.set(0.0f, 0.0f, 2.0f);
	mass.axial.matrix.mult_point(&bottom);
	from = top;
	to = from + hit_velocity * 2.0f;
	phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.coll_matcher);
	if (phys_collide_history(server)->get_first())
		top_dist = from.dist(hit);
	else
		top_dist = 10000.0f;
	from = bottom;
	to = from + hit_velocity * 2.0f;
	phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.coll_matcher);
	if (phys_collide_history(server)->get_first())
		bottom_dist = from.dist(hit);
	else
		bottom_dist = 10000.0f;
	if (top_dist < bottom_dist)
		spin_speed.set(360.0f, 0.0f, 0.0f);
	else
		spin_speed.set(-360.0f, 0.0f, 0.0f);
}

bool actor_proj_incend_grenade_e::find_plane(entity_t *entity, vec3_t *pos, vec4_t *plane, float *dist)
{
	if (!entity)
		return false;
	if ((entity->type & 0x100) != 0x100)
		return false;
	world_e *world = (world_e *)entity;
	if (!world->mesh_item)
		return false;
	world->mass.axial.inverse.mult_point(pos);
	*dist = 100000.0f;
	bool found = false;
	c_item_t *item = world->mesh_item;
	if (!item)
		return false;
	world_meshes_t *data = (world_meshes_t *)item->get_mem_fix();
	if (!data)
		return false;
	unsigned int count = data->count;
	for (unsigned int i = 0; i < count; i++) {
		world_mesh_t *mesh = data->meshes[i];
		if (!mesh || !(mesh->flags & WMF_PLANAR))
			continue;
		float d = get_plane_dist(*pos, mesh->plane);
		if (!(d < *dist) || pos->dist(mesh->center) > mesh->radius || mesh->plane[1] < 0.0f)
			continue;
		*dist = d;
		*plane = mesh->plane;
		found = true;
	}
	world->mesh_item->unfix(1);
	return found;
}

void actor_proj_incend_grenade_e::draw(const vec3_t &camera)
{
	if (state >= 2)
		draw_enabled = false;
	actor_model_e::draw(camera);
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

// Nearest side of the box of a barrel or crate, seen from pos (made local to the object): its normal and the squared distance.
bool class_12da78::sub_47680(entity_t *entity, vec3_t *pos, vec4_t *normal, float *dist)
{
	if (!entity)
		return false;
	if ((entity->type & 2) != 2)
		return false;
	if (entity->get_classname() != classname_barrel && entity->get_classname() != classname_crate)
		return false;
	object_e *object = (object_e *)entity;
	mass_t &mass = object->mass;
	mass.axial.inverse.mult_point(pos);
	const vec3_t &size = mass.dimensions;
	const float *p = pos->dp();
	normal->set(0.0f, 0.0f, 0.0f, 0.0f);
	float near_side;
	float far_side;
	float best;
	near_side = p[0] - size[0];
	near_side *= near_side;
	far_side = p[0] + size[0];
	far_side *= far_side;
	if (near_side < far_side) {
		best = near_side;
		normal->set(0.0f, 0.0f, 0.0f, 0.0f);
		(*normal)[0] = 1.0f;
	} else {
		best = far_side;
		normal->set(0.0f, 0.0f, 0.0f, 0.0f);
		(*normal)[0] = -1.0f;
	}
	near_side = p[1] - size[1];
	near_side *= near_side;
	far_side = p[1] + size[1];
	far_side *= far_side;
	if (near_side < far_side && near_side < best) {
		best = near_side;
		normal->set(0.0f, 0.0f, 0.0f, 0.0f);
		(*normal)[1] = 1.0f;
	}
	near_side = p[2] - size[2];
	near_side *= near_side;
	far_side = p[2] + size[2];
	far_side *= far_side;
	if (near_side < far_side) {
		if (near_side < best) {
			normal->set(0.0f, 0.0f, 0.0f, 0.0f);
			(*normal)[2] = -1.0f;
		}
	} else if (far_side < best) {
		normal->set(0.0f, 0.0f, 0.0f, 0.0f);
		(*normal)[2] = 1.0f;
	}
	float length = normal->length_squared();
	if (length) {
		length = 1.0f / (float)sqrt(length);
		(*normal)[0] *= length;
		(*normal)[1] *= length;
		(*normal)[2] *= length;
		(*normal)[3] *= length;
	}
	*dist = best;
	return true;
}

void actor_proj_incend_grenade_e::vf_134(const vec3_t &velocity)
{
	class_12d858::vf_134(velocity);
	vec3_t dir = velocity;
	dir.normalize();
	cartes_2_ypr(&dir, dir);
	yaw = dir[1];
}

void actor_proj_incend_grenade_e::store_user_state(void *file)
{
	int version = 1;
	class_12d858::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &spin, sizeof(spin));
	vfs_write(file, &spin_speed, sizeof(spin_speed));
	vfs_write(file, &yaw, 4);
	vfs_write(file, &resting, 1);
	vfs_write(file, &rest_rotation, sizeof(rest_rotation));
	vfs_write(file, &first_velocity, sizeof(first_velocity));
	vfs_write(file, &damage, 4);
	float left = explode_time - (float)get_time();
	vfs_write(file, &left, 4);
}

void actor_proj_incend_grenade_e::restore_user_state(void *file)
{
	class_12d858::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &spin, sizeof(spin));
	vfs_read(file, &spin_speed, sizeof(spin_speed));
	vfs_read(file, &yaw, 4);
	vfs_read(file, &resting, 1);
	vfs_read(file, &rest_rotation, sizeof(rest_rotation));
	vfs_read(file, &first_velocity, sizeof(first_velocity));
	vfs_read(file, &damage, 4);
	float left;
	vfs_read(file, &left, 4);
	explode_time = (float)server->loc_time + left;
}
