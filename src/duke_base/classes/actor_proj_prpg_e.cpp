// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/gen/actor_proj_prpg_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"
#include "game/gen/jet_exhaust_e.h"
#include "p3/if_rend.h"
#include "p3/if_vfs.h"
#include "p3/p3_collide.h"

const char *classname_actor_proj_prpg = "actor_proj_prpg";

void actor_proj_prpg_e::physics()
{
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
	entity_base_t *shield = sub_39920();
	if (shield) {
		mass.stop_matcher.deny_ptr(shield);
		mass.coll_matcher.deny_ptr(shield);
	}
}

actor_proj_prpg_e::actor_proj_prpg_e()
{
	gravity_disabled = true;
	field_bd4.set(0.0f, 360.0f, 0.0f);
	hit_sound = 0;
	exploded = false;
	mass.physics = 0;
	damage_radius = 150.0f;
	time_left = 1.0f;
	trace_offset.set(0.0f, -5.0f, 0.0f);
	exhaust = 0;
	damage = 20.0f;
}

actor_proj_prpg_e::~actor_proj_prpg_e()
{
}

void actor_proj_prpg_e::destroy()
{
	class_12da78::destroy();
	if (hit_sound) {
		snd_delete(hit_sound);
	}
	hit_sound = 0;
}

void actor_proj_prpg_e::init()
{
	class_12da78::init();
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(2, 0x100, false);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.accept_superset(2, 0x400000, true);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	if (snd_new)
		hit_sound = snd_new("sounds/e01/weap/pipe_hit.ogg", 1, server);
	entity_base_t *child = child_list;
	while (child) {
		if (stricmp(child->name, "jet_exhaust") == 0)
			exhaust = (jet_exhaust_e *)child;
		if (child)
			child = child->next_in_context;
		if (exhaust)
			exhaust->set_transforms_dirty();
	}
	set_transforms_dirty();
}

// Not matched yet (4 bytes, see near/4f480.cpp); kept because it emits the vec3_t operators at 0x43c0 and 0x44b30.
void actor_proj_prpg_e::c_handler()
{
	class_12da78::c_handler();
	if (exploded == true) {
		if (exhaust) {
			exhaust->active.send(sid, uid, 0);
			if (exhaust->get_count() > 0)
				return;
		}
		if (!replicated)
			srv_kill(server, this);
		return;
	}
	float frame_time = server->loc_tdelta;
	time_left -= frame_time;
	if (time_left < 0.0f)
		vf_136(mass.r_position);

	vec3_t from;
	from = get_world_pos();
	vec3_t to;
	to = from + mass.position_velocity * get_tdelta();
	vec3_t step = mass.position_velocity * server->loc_tdelta;
	if (step.length_squared() > get_world_pos().dist_squared(launch_position))
		from = launch_position;
	else
		from = from - step;
	vec3_t offset;
	mass.axial.matrix.mult_vector(&offset, trace_offset);
	from += offset;
	to += offset;
	colldesc_t *hit = phys_ray_test(server, from, to, &mass.coll_matcher, &mass.stop_matcher);
	if (hit) {
		entity_t *entity = hit->entity;
		if (!(entity->type & 2 && entity->type_user & 0x20) || ((class_12b838 *)entity)->state < 20)
			vf_136(hit->local_pos);
	}
	if (draw_enabled) {
		mass.r_position += mass.position_velocity * server->loc_tdelta;
		cartes_2_ypr(&mass.c_rotation, mass.position_velocity);
		set_transforms_dirty();
	}
}

void actor_proj_prpg_e::vf_136(vec3_t position)
{
	entity_t *entity;

	mass.r_position = position;
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	set_transforms_dirty();
	update_transforms();
	vf_135(damage_radius, damage, 0);
	entity = game_module->sub_e9120(server, classname_actor_explo, 0);
	if (entity) {
		if (strcmp("actor_explo", entity->get_classname()) == 0) {
			actor_explo_e *explo = (actor_explo_e *)entity;
			explo->vf_132("Effect 1");
			explo->mass.r_position = mass.r_position;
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
			debris->mass.r_position = mass.r_position;
		}
		entity->init();
	}
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
		if (child->type & 0x40 && stricmp(child->name, "prpg_light") == 0)
			((object_e *)child)->mass.distance *= 2.0f;
	}
	exploded = true;
	draw_enabled = false;
}

void actor_proj_prpg_e::draw(const vec3_t &camera)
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

void actor_proj_prpg_e::store_user_state(void *file)
{
	int version = 1;
	class_12da78::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &field_bd4, sizeof(vec3_t));
	vfs_write(file, &launch_position, sizeof(vec3_t));
	vfs_write(file, &trace_offset, sizeof(vec3_t));
}

void actor_proj_prpg_e::restore_user_state(void *file)
{
	int version;
	class_12da78::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &field_bd4, sizeof(vec3_t));
	vfs_read(file, &launch_position, sizeof(vec3_t));
	vfs_read(file, &trace_offset, sizeof(vec3_t));
}
