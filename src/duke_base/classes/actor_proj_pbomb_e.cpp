// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/map_settings_e.h"
#include "game/api.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include "game/world_mesh.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "pmd/engine_inline.h"
#include "p3/p3_defs.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/game_module_t.h"
#include "game/gen/class_12b838.h"
#include "game/monst_types.h"

const char *classname_actor_proj_pbomb = "actor_proj_pbomb";

actor_proj_pbomb_e::actor_proj_pbomb_e()
{
	gravity_disabled = false;
	bounced = false;
	landed = false;
	field_c0c = true;
	spin.set(-360.0f, 0.0f, 0.0f);
	angles.set(0.0f, 0.0f, 0.0f);
	rest_rotation.set(0.0f, 0.0f, 0.0f);
	field_bfc = false;
	field_c38 = 0;
	field_c3c = 0;
	field_c40 = 0;
	damage_radius = 150.0f;
	field_c2c = 0.5f;
	field_c30 = 0.4f;
	damage = 45.0f;
	field_c34 = true;
}

actor_proj_pbomb_e::~actor_proj_pbomb_e()
{
}

void actor_proj_pbomb_e::init()
{
	class_12da78::init();
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(0x200000, 0x400, false);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x80, false);
	mass.stop_matcher.deny_superset(2, 0x80, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	if (snd_new)
		field_c38 = snd_new("sounds/e01/weap/pipe_hit.ogg", 1, server);
	mass.dimensions.set(5.0f, 5.0f, 5.0f);
	gravity_force.set(0.0f, -(float)atof(cvar_get("g_gravity")->get_value()), 0.0f);
	gravity_force *= 33.3f;
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings)
		gravity_force *= settings->gravity_scale * 0.01f;
}

void actor_proj_pbomb_e::c_handler()
{
	actor_player_e *player = game_module->sub_e7060(0);
	class_12da78::c_handler();
	if (field_bfc == true) {
		sub_4b220();
		return;
	}
	if (player) {
		update_transforms();
		player->update_transforms();
		mass.bbox.transform(&mass.axial.matrix);
		player->mass.bbox.transform(&player->mass.axial.matrix);
		if (player->mass.bbox.intersect_trans(&mass.bbox) || player->mass.bbox.overlap_trans(&mass.bbox)
			|| mass.bbox.intersect_trans(&player->mass.bbox) || mass.bbox.overlap_trans(&player->mass.bbox)) {
			if (!field_c34) {
				player->sub_792f0(2, 1, 1, true, true);
				srv_kill(server, this);
			}
			field_c34 = true;
		} else
			field_c34 = false;
	}
	if (mass.position_velocity.length_squared() < 0.001f)
		on_ground = true;
	else
		on_ground = false;
}

void actor_proj_pbomb_e::touch(colldesc_t *c)
{
	if (bounced)
		return;
	class_12da78::touch(c);
	if (!mass.stop_matcher.validate(c->entity))
		return;
	vec3_t &velocity = mass.position_velocity;
	probe = velocity;
	float dt = (float)server->loc_tdelta;
	vec3_t n;
	n[0] = 0.0f;
	n[1] = 1.0f;
	n[2] = 0.0f;
	vec3_t up(0.0f, 1.0f, 0.0f);
	if (dt == 0.0f)
		return;
	landed = true;
	rest_rotation.set(0.0f, 0.0f, 0.0f);
	entity_t *entity = c->entity;
	if (entity->type & 0x100) {
		vec3_t incoming = velocity;
		sub_398b0(c, &n);
		if (n.length_squared() < 0.5f) {
			vec3_t position = get_world_pos();
			vec4_t normal;
			float dist;
			if (!find_plane(entity, &position, &normal, &dist)) {
				sub_39000(entity, 0.3f, true, false);
				return;
			}
			n.set(normal[0], normal[1], normal[2]);
			n.normalize();
			mass.r_position += n;
			field_c0c = false;
			rest_rotation = up - n * vec3_dot(n, up);
			cartes_2_ypr(&rest_rotation, rest_rotation);
			return;
		}
		rest_rotation = up - n * vec3_dot(n, up);
		cartes_2_ypr(&rest_rotation, rest_rotation);
		float dot = vec3_dot(n, incoming * -1.0f);
		bounce_velocity = n * 2.0f * dot + incoming;
		float speed = bounce_velocity.length();
		if (speed > 200.0f) {
			bounce_velocity *= field_c2c;
			landed = false;
		} else
			bounce_velocity *= field_c30;
		if (bounce_velocity.length() > 50.0f) {
			bounced = true;
			if (field_c38) {
				snd_position(field_c38, get_world_pos());
				float volume = 1.0f;
				if (speed < 200.0f)
					volume = speed * 0.003f;
				else
					sub_8bb60(250000.0f);
				snd_volume(field_c38, volume);
				snd_play(field_c38);
			}
		}
	} else if (entity->type & 2) {
		if ((entity->type_user & 0x20) && mass.position_velocity.length_squared() >= 20000.0f) {
			class_12b838 *monster = (class_12b838 *)entity;
			monst_alert_t alert;
			alert.kind = 1;
			alert.position = get_world_pos();
			monster->vf_190(&alert);
		}
		sub_398b0(c, &n);
		if (n.length_squared() < 0.5f) {
			vec3_t position = get_world_pos();
			vec4_t normal;
			float dist;
			if (!sub_47680(entity, &position, &normal, &dist)) {
				sub_39000(entity, 0.3f, true, false);
				return;
			}
			n.set(normal[0], normal[1], normal[2]);
			n.normalize();
			mass.r_position += n;
			field_c0c = false;
			return;
		}
		vec3_t incoming = velocity;
		float dot = vec3_dot(n, incoming * -1.0f);
		bounce_velocity = n * 2.0f * dot + incoming;
		if (bounce_velocity.length() > 200.0f) {
			bounce_velocity *= field_c2c;
			landed = false;
		} else
			bounce_velocity *= field_c30;
		if (bounce_velocity.length() > 50.0f)
			bounced = true;
	}
	if (!bounced) {
		field_c0c = false;
		velocity.set(0.0f, 0.0f, 0.0f);
	}
}

void actor_proj_pbomb_e::vf_132()
{
	field_bfc = true;
}

void actor_proj_pbomb_e::sub_4b220()
{
	if (pending_signal)
		return;
	vf_135(damage_radius, damage, 0);
	sub_8bb60(2250000.0f);
	if (!field_c40)
		field_c40 = 1;
	entity_t *entity = game_module->sub_e9120(server, classname_actor_explo, 0);
	if (entity) {
		if (strcmp("actor_explo", entity->get_classname()) == 0) {
			actor_explo_e *explo = (actor_explo_e *)entity;
			explo->vf_132("Effect 1");
			explo->mass.r_position = mass.r_position;
			explo->field_c30 = (field_c40 - 1) * 0.5f + 1.0f;
			explo->field_c34 = field_c40;
		}
		entity->init();
	}
	entity = game_module->sub_e9120(server, classname_actor_debris, 0);
	if (entity) {
		if (strcmp("actor_debris", entity->get_classname()) == 0) {
			actor_debris_e *debris = (actor_debris_e *)entity;
			debris->sub_655b0("metal");
			debris->sub_65780("force_multiplier", 3.0f);
			debris->sub_65780("amount_min", 5.0f);
			debris->sub_65780("amount_max", 8.0f);
			debris->sub_65780("scale_min", 0.4f);
			debris->sub_65780("scale_max", 0.6f);
			debris->sub_65780("flare_deg", 360.0f);
			debris->mass.r_position = get_world_pos();
		}
		entity->init();
	}
	if (!replicated)
		srv_kill(server, this);
}

void actor_proj_pbomb_e::physics()
{
	float dt = (float)server->loc_tdelta;
	if (bounced == true) {
		sub_4b8c0();
		bounced = false;
		mass.position_velocity = bounce_velocity;
	}
	if (field_c0c == true)
		vf_136();
	field_c0c = true;
	if (angles[0] != 0.0f) {
		angles[0] = (float)fmod(angles[0], 360.0f);
		if (angles[0] < 0.0f)
			angles[0] += 360.0f;
	}
	if (landed == true) {
		spin -= spin * (dt * 15.0f);
		if (spin.length() < 10.0f) {
			float turn = 0.0f;
			dt *= 360.0f;
			if (angles[0] >= 0.0f && angles[0] < 90.0f) {
				turn = -dt;
				if (turn < -angles[0])
					turn = -angles[0];
			} else if (angles[0] >= 90.0f && angles[0] < 180.0f) {
				turn = dt;
				if (turn > 180.0f - angles[0])
					turn = 180.0f - angles[0];
			} else if (angles[0] >= 180.0f && angles[0] < 270.0f) {
				turn = -dt;
				if (turn < -(angles[0] - 180.0f))
					turn = -(angles[0] - 180.0f);
			} else if (angles[0] >= 270.0f && angles[0] < 360.0f) {
				turn = dt;
				if (turn > 360.0f - angles[0])
					turn = 360.0f - angles[0];
			}
			angles[0] += turn;
		} else
			angles += spin * dt;
		set_transforms_dirty();
	} else
		angles += spin * dt;
	mass.c_rotation = angles;
	if (landed == true) {
		if (rest_rotation[0] == 0.0f && rest_rotation[2] == 0.0f)
			mass.c_rotation[1] = rest_yaw;
		else
			mass.c_rotation += rest_rotation;
	} else
		mass.c_rotation[1] = rest_yaw;
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
	entity_base_t *owner = sub_39920();
	if (owner) {
		mass.coll_matcher.deny_ptr(owner);
		mass.stop_matcher.deny_ptr(owner);
	}
}

void actor_proj_pbomb_e::sub_4b8c0()
{
	vec3_t bottom(0.0f, 0.0f, -2.0f);
	mult_point_matrix(&bottom, &bottom, &mass.axial.matrix, 1, 12, 12);
	vec3_t top(0.0f, 0.0f, 2.0f);
	mult_point_matrix(&top, &top, &mass.axial.matrix, 1, 12, 12);
	vec3_t from = bottom;
	vec3_t hit;
	vec3_t to(0.0f, 0.0f, 0.0f);
	to = from + probe * 2.0f;
	phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.stop_matcher);
	float bottom_distance;
	if (phys_collide_history(server)->get_first())
		bottom_distance = from.dist(hit);
	else
		bottom_distance = 10000.0f;
	from = top;
	to = from + probe * 2.0f;
	phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.stop_matcher);
	float top_distance;
	if (phys_collide_history(server)->get_first())
		top_distance = from.dist(hit);
	else
		top_distance = 10000.0f;
	if (bottom_distance < top_distance)
		spin.set(360.0f, 0.0f, 0.0f);
	else
		spin.set(-360.0f, 0.0f, 0.0f);
}

void actor_proj_pbomb_e::vf_136()
{
	object_e::force_insert(gravity_force, (float)server->loc_tdelta);
}

void actor_proj_pbomb_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	if (game_module->sub_e6eb0()) {
		matrix_t m;
		vec3_t rotation;
		vec3_t last;
		vec3_t point;
		int i, j;

		m.unify();
		m.translate(get_world_pos());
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
	if (game_module->sub_e6eb0() > 2) {
		matrix_t m;
		m.unify();
		rend_push_mult(&m, &m);
		vec3_t from(0.0f, 0.0f, -20.0f);
		mult_point_matrix(&from, &from, &mass.axial.matrix, 1, 12, 12);
		vec3_t to(0.0f, 0.0f, 20.0f);
		mult_point_matrix(&to, &to, &mass.axial.matrix, 1, 12, 12);
		rend_set_projection_type((projection_mode_t)1);
		rend_line_plain(0xffff, from, to);
		rend_pop();
	}
}

void actor_proj_pbomb_e::vf_134(const vec3_t &velocity)
{
	class_12d858::vf_134(velocity);
	vec3_t dir = velocity;
	dir.normalize();
	cartes_2_ypr(&dir, dir);
	rest_yaw = dir[1];
}

void actor_proj_pbomb_e::store_user_state(void *file)
{
	int version = 1;
	class_12d858::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &angles, 12);
	vfs_write(file, &spin, 12);
	vfs_write(file, &rest_yaw, 4);
	vfs_write(file, &landed, 1);
	vfs_write(file, &rest_rotation, 12);
	vfs_write(file, &field_c34, 1);
}

void actor_proj_pbomb_e::restore_user_state(void *file)
{
	class_12d858::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &angles, 12);
	vfs_read(file, &spin, 12);
	vfs_read(file, &rest_yaw, 4);
	vfs_read(file, &landed, 1);
	vfs_read(file, &rest_rotation, 12);
	vfs_read(file, &field_c34, 1);
}

void actor_proj_pbomb_e::destroy()
{
	class_12da78::destroy();
	if (field_c38) {
		snd_delete(field_c38);
	}
	field_c38 = 0;
}

// Folded by the linker with the copy of actor_proj_homing_grenade_e (0x44670).
bool actor_proj_pbomb_e::find_plane(entity_t *entity, vec3_t *pos, vec4_t *plane, float *dist)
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
