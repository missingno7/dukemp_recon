// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/actor_mover_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_camera_e.h"
#include "p3/p3_collide.h"

const char *classname_actor_mover = "actor_mover";

extern const float units_per_meter;	// 0x145b90: 52, defined in another object; name ours

actor_mover_e::actor_mover_e()
{
	type_user |= 4;
	mass.steady = false;
	on_ground = false;
	mass.physics = true;
	friction = 1.0f;
	friction_scale = 1.0f;
	ground_plane.set(0.0f, 0.0f, 0.0f);
	sliding = false;
	gravity_disabled = false;
}

actor_mover_e::~actor_mover_e()
{
}

void actor_mover_e::c_handler()
{
	actor_model_e::c_handler();
	apply_friction();
}

void actor_mover_e::check_ground()
{
	on_ground = false;
	if (mass.physics && !mass.steady) {
		vec3_t from, to, size, normal;
		from = get_world_pos() - vec3_t(0.0f, 0.1f, 0.0f);
		to = get_world_pos() - vec3_t(0.0f, mass.dimensions[1], 0.0f) + vec3_t(0.0f, 0.1f, 0.0f);
		to[1] -= units_per_meter * 0.06f;
		size = mass.dimensions;
		size[1] = 0.1f;
		colldesc_t *hit = phys_bound_test(server, from, to, size, &mass.stop_matcher, &mass.stop_matcher);
		if (hit) {
			if (hit->entity->type & 0x100) {
				normal.set(hit->plane[0], hit->plane[1], hit->plane[2]);
				vec3_normalize(&normal);
				if (normal[1] > 0.0f && vec3_dot(normal, vec3_t(0.0f, 1.0f, 0.0f)) < 0.7f) {
					sliding = true;
				}
			}
			on_ground = true;
			ground_plane = hit->plane;
			object_e *other = (object_e *)hit->entity;
			touch(hit);
			hit->entity = this;
			if (other->type & 0x100) {
				other->touch(hit);
			}
		}
	}
}

void actor_mover_e::apply_friction()
{
	float dt = (float)get_tdelta();
	vec3_t velocity;
	velocity.set(mass.position_velocity[0], 0.0f, mass.position_velocity[2]);
	if (on_ground && velocity[0] * velocity[0] + velocity[2] * velocity[2] > 0.0001) {
		float force = friction_scale * friction * mass.weight;
		vec3_t dir;
		dir = velocity;
		dir[0] = -dir[0];
		dir[2] = -dir[2];
		dir.normalize();
		dir = dir * force;
		dir = dir * dt;
		dir = velocity + dir;
		if ((dir - velocity).length_squared() > velocity.length_squared()) {
			velocity.set(0.0f, 0.0f, 0.0f);
		} else {
			velocity = dir;
		}
		mass.position_velocity.set(velocity[0], mass.position_velocity[1], velocity[2]);
	}
}

// On a floor that is not too steep the horizontal step follows the slope: the same length, along the ground.
void actor_mover_e::move_along_ground(const vec3_t &delta)
{
	vec3_t line[2];
	vec3_t ground[2];
	vec3_t move;
	move = delta;
	if (on_ground && mass.position_velocity[1] <= 0.0f) {
		vec3_t normal(ground_plane[0], ground_plane[1], ground_plane[2]);
		mass.axial.inverse.mult_vector(&normal);
		if (normal[1] != 0.0f) {
			normal[0] = 0.0f;
			normal.normalize();
			if (vec3_dot(normal, vec3_t(0.0f, 1.0f, 0.0f)) >= 0.7f) {
				line[0].reset();
				line[1].set(delta[0], 0.0f, delta[2]);
				get_plane_normal_point(line[0], ground_plane, &ground[0], 0);
				get_plane_normal_point(line[1], ground_plane, &ground[1], 0);
				line[0] = ground[1] - ground[0];
				line[0].normalize();
				line[0].mulm(line[0], line[1].length());
				move[0] = line[0][0];
				move[1] += line[0][1];
				move[2] = line[0][2];
			} else if (normal[2] < 0.0f) {
				move.set(0.0f, 0.0f, 0.0f);
			}
		}
	}
	set_delta(move);
}

void actor_mover_e::apply_acceleration(const vec3_t &acceleration)
{
	vec3_t force = acceleration * mass.weight * 1000.0f;
	if (force.length_squared() > 0.001f) {
		force_insert(force, 0.001f);
	}
}

void actor_mover_e::physics()
{
	object_e::physics();
	apply_gravity();
}

void actor_mover_e::touch(colldesc_t *hit)
{
	object_e::touch(hit);
	if (hit->entity && (hit->entity->type & 0x1000000)) {
		sliding = true;
	}
}

void actor_mover_e::apply_gravity()
{
	if (mass.physics && !mass.steady && !gravity_disabled && (sliding || !on_ground)) {
		vec3_t force;
		game_module->sub_e7e00(this, &force);
		force_insert(force, (float)server->loc_tdelta);
	}
	sliding = false;
}

void actor_mover_e::vf_99(camera_shot_t *shot)
{
	shot->position = mass.r_position;
	ypr_2_cartes(&shot->rotation, mass.c_rotation);
	shot->rotation += shot->position;
}

void actor_mover_e::vf_95()
{
	gravity_disabled_saved = gravity_disabled;
	gravity_disabled = true;
	class_137000::vf_95();
}

void actor_mover_e::vf_96()
{
	gravity_disabled = gravity_disabled_saved;
	actor_model_e::vf_96();
}


void actor_mover_e::store_user_state(void *file)
{
	int version = 1;
	actor_model_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &gravity_disabled, 1);
	vfs_write(file, &on_ground, 1);
	vfs_write(file, &friction, 4);
	vfs_write(file, &mass.physics, 1);
	vfs_write(file, &mass.steady, 1);
	vfs_write(file, &mass.position_velocity, sizeof(vec3_t));
	vfs_write(file, &mass.r_position, sizeof(vec3_t));
	vfs_write(file, &mass.c_rotation, sizeof(vec3_t));
	int count = force_table.get_count();
	vfs_write(file, &count, 4);
	for (vdatalist_t::node_t *node = force_table.get_first(); node; node = force_table.get_next(node)) {
		vfs_write(file, force_table.get_data(node), sizeof(object_force_t));
	}
}

void actor_mover_e::restore_user_state(void *file)
{
	int version;
	int count;
	object_force_t force;
	actor_model_e::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &gravity_disabled, 1);
	vfs_read(file, &on_ground, 1);
	vfs_read(file, &friction, 4);
	vfs_read(file, &mass.physics, 1);
	vfs_read(file, &mass.steady, 1);
	vfs_read(file, &mass.position_velocity, sizeof(vec3_t));
	vfs_read(file, &mass.r_position, sizeof(vec3_t));
	vfs_read(file, &mass.c_rotation, sizeof(vec3_t));
	force_table.remove_all();
	vfs_read(file, &count, 4);
	while (count--) {
		vfs_read(file, &force, sizeof(object_force_t));
		force_insert(force.force, force.time);
	}
	set_transforms_dirty();
}
