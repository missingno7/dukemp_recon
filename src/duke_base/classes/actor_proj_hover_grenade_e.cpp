// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_hover_grenade_e.h"
#include "game/gen/class_12a088.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/world_mesh.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "pmd/engine_inline.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>


const char *classname_actor_proj_hover_grenade = "actor_proj_hover_grenade";
#include "game/gravity.h"	// here: its variables stand behind the class name in the original

static inline void vec3_scale(vec3_t *r, const vec3_t &v, float f)
{
	V3_SCALE(r->dp(), v.dp(), f);
}

actor_proj_hover_grenade_e::actor_proj_hover_grenade_e()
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
	damage = 40.0f;
	spin_speed.set(0.0f, 360.0f, 0.0f);
	triggered = false;
	bounce_sound = 0;
	spin_sound = 0;
	shoot_sound = 0;
	damage_radius = 150.0f;
}

void actor_proj_hover_grenade_e::vf_132()
{
	triggered = true;
}

// The linker folded this copy with actor_proj_incend_grenade_e::vf_134 (0x47880).
void actor_proj_hover_grenade_e::vf_134(const vec3_t &velocity)
{
	class_12d858::vf_134(velocity);
	vec3_t dir = velocity;
	dir.normalize();
	cartes_2_ypr(&dir, dir);
	yaw = dir[1];
}

actor_proj_hover_grenade_e::~actor_proj_hover_grenade_e()
{
}

void actor_proj_hover_grenade_e::destroy()
{
	class_12da78::destroy();
	if (bounce_sound)
		snd_delete(bounce_sound);
	if (spin_sound)
		snd_delete(spin_sound);
	if (shoot_sound)
		snd_delete(shoot_sound);
	bounce_sound = 0;
}

// The linker folded this copy with actor_proj_prpg_e::draw (0x4f980).
void actor_proj_hover_grenade_e::draw(const vec3_t &camera)
{
	class_12da78::draw(camera);
	if (game_module->sub_e6eb0()) {
		matrix_t m;
		vec3_t rotation;
		vec3_t last;
		vec3_t point;
		int i, j;

		m.unify();
		m.translate(mass.r_position);
		rend_push_mult(&m, &m);
		rend_set_projection_type((projection_mode_t)1);
		for (i = 0; i <= 360; i += 30) {
			last.set(0.0f, 0.0f, damage_radius);
			rotation.set(0.0f, i, 0.0f);
			last.rotate(rotation);
			for (j = 30; j <= 360; j += 30) {
				point.set(0.0f, 0.0f, damage_radius);
				rotation.set(j, i, 0.0f);
				point.rotate(rotation);
				rend_line_plain(0xff00ff, point, last);
				last = point;
			}
		}
		for (i = 0; i <= 360; i += 30) {
			last.set(0.0f, 0.0f, damage_radius);
			rotation.set(i, 0.0f, 0.0f);
			last.rotate(rotation);
			for (j = 30; j <= 360; j += 30) {
				point.set(0.0f, 0.0f, damage_radius);
				rotation.set(i, j, 0.0f);
				point.rotate(rotation);
				rend_line_plain(0xff00ff, point, last);
				last = point;
			}
		}
		rend_pop();
	}
}

void actor_proj_hover_grenade_e::init()
{
	class_12da78::init();
	state = 0;
	explode_time = 0.0f;
	vf_98(vec3_t(5.0f, 5.0f, 5.0f));
	fuse_time = (float)server->loc_time + 5.0f;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400000, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.deny_superset(2, 0x2000, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400000, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	if (snd_new) {
		bounce_sound = snd_new("sounds/e01/weap/pipe_hit.ogg", 1, server);
		spin_sound = snd_new("sounds/e03/monst/rat_bomb_spin.ogg", 5, server);
		shoot_sound = snd_new("sounds/e03/monst/rat_bomb_shoot.ogg", 5, server);
	}
}

// Flies, spins up, rises over the ground and shoots to all sides before it explodes.
void actor_proj_hover_grenade_e::c_handler()
{
	float now = (float)server->loc_time;
	class_12da78::c_handler();
	if (triggered) {
		vf_136(5);
		return;
	}
	if (!state && mass.position_velocity.length_squared() > 0.001f)
		spin += vec3_t(1.0f, 1.0f, 1.0f) * ((float)server->loc_tdelta * 360.0f);
	else if (state > 0)
		spin += vec3_t(0.0f, 2000.0f, 0.0f) * (float)server->loc_tdelta;
	if (state > 0 && now > explode_time) {
		state++;
	} else if (!state && now > fuse_time) {
		state = 1;
		explode_time = (float)server->loc_time + 0.5f;
	}
	if (state == 1) {
		falling = false;
		resting = false;
		if (spin_sound && !snd_playing(spin_sound)) {
			snd_position(spin_sound, get_world_pos());
			snd_play(spin_sound);
			spin.set(0.0f, 0.0f, 0.0f);
			spin_speed.set(0.0f, 0.0f, 0.0f);
			explode_time = now + 0.25f;
		}
		if (rand() & 1)
			burn_point = mass.r_position + vec3_t(0.0f, 60.0f, 0.0f);
		else
			burn_point = mass.r_position + vec3_t(0.0f, 15.0f, 0.0f);
	} else if (state == 2) {
		if (mass.r_position[1] < burn_point[1]) {
			mass.r_position[1] += (float)server->loc_tdelta * 100.0f;
			if (mass.r_position[1] < burn_point[1])
				explode_time = now + 10.0f;
			else
				explode_time = now + 0.5f;
		}
		falling = false;
		gravity_disabled = true;
	} else if (state == 3) {
		if (shoot_sound && !snd_playing(shoot_sound)) {
			snd_position(shoot_sound, get_world_pos());
			snd_play(shoot_sound);
			explode_time = now + 0.7f;
		}
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		direction[1] = 0.0f;
		actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
		if (bullet) {
			bullet->init();
			bullet->damage = damage * 0.1f;
			if (bullet->damage < 1.0f)
				bullet->damage = 1.0f;
			if ((bullet->type & 2) && (bullet->type_user & 0x400)) {
				bullet->mass.r_position = get_world_pos();
				bullet->mass.position_velocity = direction * 200.0f;
				bullet->sub_39000(this, 10.0f, true, false);
				if (field_bd0)
					bullet->sub_39000(field_bd0, 10.0f, true, true);
			}
		}
		falling = false;
	} else if (state == 4) {
		falling = false;
		vf_136(-1);
	}
}

void actor_proj_hover_grenade_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (type != 3 && !(owner->type_user & 0x400000))
		triggered = true;
}

void actor_proj_hover_grenade_e::touch(colldesc_t *c)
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
	vec3_t up(0.0f, 1.0f, 0.0f);
	if (entity->type & 0x100) {
		vec3_t d = velocity;
		sub_398b0(c, &n);
		if (V3_DOT(n, n) < 0.5f) {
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
			rest_rotation = up - n * vec3_dot(n, up);
			cartes_2_ypr(&rest_rotation, rest_rotation);
			return;
		}
		rest_rotation = up - n * vec3_dot(n, up);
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
		if (bounce_velocity.length() > 20.0f) {
			bounced = true;
			if (bounce_sound) {
				snd_position(bounce_sound, get_world_pos());
				float volume = 1.0f;
				if (speed < 200.0f)
					volume = speed * 0.003f;
				snd_volume(bounce_sound, volume);
				snd_play(bounce_sound);
			}
		} else if (!state) {
			state = 1;
			explode_time = (float)get_time() + 3.0f;
		}
	} else if (c->entity->type & 2) {
		sub_398b0(c, &n);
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
		vec3_t d = mass.physics_delta * (1.0f / dt);
		float dot = vec3_dot(n, d * -1.0f);
		bounce_velocity = n * 2.0f * dot + d;
		if (bounce_velocity.length() > 200.0f) {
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

void actor_proj_hover_grenade_e::vf_136(int amount)
{
	entity_t *entity;
	if (pending_signal)
		return;
	if (amount >= 0)
		damage = (float)amount;
	vf_135(damage_radius, damage, field_bd0);
	entity = game_module->sub_e9120(server, classname_actor_explo, 0);
	if (entity) {
		if (!strcmp("actor_explo", entity->get_classname())) {
			actor_explo_e *explo = (actor_explo_e *)entity;
			explo->vf_132("Sprite Explo1");
			explo->mass.r_position = mass.r_position;
		}
		entity->init();
	}
	entity = game_module->sub_e9120(server, classname_actor_debris, 0);
	if (entity) {
		if (!strcmp("actor_debris", entity->get_classname())) {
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
	draw_enabled = false;
	if (!replicated)
		srv_kill(server, this);
}

// Same gravity as in actor_proj_incend_grenade_e.
void actor_proj_hover_grenade_e::vf_137()
{
	vec3_t force(0.0f, -cvar_gravity(server->loc_time), 0.0f);
	force *= 33.3f;
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings)
		force *= settings->gravity_scale * 0.01f;
	force_insert(force, (float)server->loc_tdelta);
}

// Bounces, falls and spins. A grenade that comes to rest turns on to the next multiple of 90 degrees.
void actor_proj_hover_grenade_e::physics()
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
	set_transforms_dirty();
}

// The nearest flat ground of a world item below a point.
bool actor_proj_hover_grenade_e::find_plane(entity_t *entity, vec3_t *pos, vec4_t *plane, float *dist)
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
	world_meshes_t *data = (world_meshes_t *)item->get_mem();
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

void actor_proj_hover_grenade_e::store_user_state(void *file)
{
	int version = 1;
	float left;
	class_12d858::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &state, 4);
	vfs_write(file, &burn_point, sizeof(burn_point));
	vfs_write(file, &bounce_velocity, sizeof(bounce_velocity));
	vfs_write(file, &bounced, 1);
	vfs_write(file, &hit_velocity, sizeof(hit_velocity));
	vfs_write(file, &resting, 1);
	vfs_write(file, &rest_rotation, sizeof(rest_rotation));
	vfs_write(file, &falling, 1);
	vfs_write(file, &bounce_fast, 4);
	vfs_write(file, &bounce_slow, 4);
	vfs_write(file, &spin, sizeof(spin));
	vfs_write(file, &yaw, 4);
	vfs_write(file, &spin_speed, sizeof(spin_speed));
	left = fuse_time - (float)get_time();
	vfs_write(file, &left, 4);
	left = explode_time - (float)get_time();
	vfs_write(file, &left, 4);
}

void actor_proj_hover_grenade_e::restore_user_state(void *file)
{
	int version;
	float left;
	class_12d858::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &state, 4);
	vfs_read(file, &burn_point, sizeof(burn_point));
	vfs_read(file, &bounce_velocity, sizeof(bounce_velocity));
	vfs_read(file, &bounced, 1);
	vfs_read(file, &hit_velocity, sizeof(hit_velocity));
	vfs_read(file, &resting, 1);
	vfs_read(file, &rest_rotation, sizeof(rest_rotation));
	vfs_read(file, &falling, 1);
	vfs_read(file, &bounce_fast, 4);
	vfs_read(file, &bounce_slow, 4);
	vfs_read(file, &spin, sizeof(spin));
	vfs_read(file, &yaw, 4);
	vfs_read(file, &spin_speed, sizeof(spin_speed));
	vfs_read(file, &left, 4);
	fuse_time = (float)get_time() + left;
	vfs_read(file, &left, 4);
	explode_time = (float)get_time() + left;
}

// Rolls forward or backward: which end of the grenade is nearer to a wall on the way?
void actor_proj_hover_grenade_e::set_spin()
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
