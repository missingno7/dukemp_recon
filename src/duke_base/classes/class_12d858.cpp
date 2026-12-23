// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include <string.h>
#include "game/gen/class_12d858.h"
#include "game/gen/class_130c50.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_collide.h"
#include "pmd/engine_inline.h"

void class_12d858::destroy()
{
	actor_model_e::destroy();
}

class_12d858::class_12d858()
{
	type_user |= 0x400;
	storeable_state = true;
	mass.physics = true;
	mass.coll_exact = true;
	mass.steady = false;
	gravity_disabled = true;
	spawn_time = 0.0f;
	now = 0.0f;
	frame_time = 0.0f;
	weapon = 0;
	shooter = 0;
	damage = 10.0f;
	damage_radius = 100.0f;
	field_bc8 = 1.0f;
	field_bcc = 1.0f;
	for (int i = 0; i < 5; i++) {
		ignored[i].used = false;
		ignored[i].field_d = false;
	}
}

class_12d858::~class_12d858()
{
	if (weapon)
		weapon->sub_51040(this);
	if (shooter)
		shooter->sub_8bab0(this);
}

void class_12d858::init()
{
	actor_mover_e::init();
	spawn_time = get_time();
	expire_time = spawn_time + 20.0f;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.accept_superset(2, 0x400000, true);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	mass.stop_matcher.deny_superset(2, 0x2000, false);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.accept_superset(2, 0x400000, true);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	int count = model_inst ? skmod_get_part_count(model_inst) : 0;
	for (int i = 0; i < count; i++) {
		if (_stricmp(skmod_get_part_name(model_inst, i), "hide") == 0)
			skmod_set_part_visible(model_inst, i, false);
	}
}

void class_12d858::c_handler()
{
	now = server->loc_time;
	actor_mover_e::c_handler();
	sub_38f70();
}

// Counts down the times of the ignored entities.
void class_12d858::sub_38f70()
{
	float dt = server->loc_tdelta;
	for (int i = 0; i < 5; i++) {
		if (ignored[i].used && !ignored[i].field_d) {
			ignored[i].time -= dt;
			if (ignored[i].time <= 0.0f && !ignored[i].field_c)
				ignored[i].used = false;
			ignored[i].field_c = false;
		}
	}
}

void class_12d858::sub_38fc0(tmatcher_t *matcher)
{
	matcher->reset_ptrs();
	for (int i = 0; i < 5; i++) {
		if (ignored[i].used)
			matcher->deny_ptr(ignored[i].entity);
	}
}

void class_12d858::sub_39000(entity_t *entity, float time, bool keep, bool forever)
{
	if (entity) {
		for (int i = 0; i < 5; i++) {
			if (ignored[i].used == true) {
				if (entity == ignored[i].entity) {
					ignored[i].time = time;
					return;
				}
			} else {
				ignored[i].used = true;
				ignored[i].time = time;
				ignored[i].entity = entity;
				ignored[i].field_c = keep;
				ignored[i].field_d = forever;
				return;
			}
		}
	}
}

void class_12d858::vf_135(float radius, float amount, entity_t *skip)
{
	vec3_t pos = get_world_pos();
	tmatcher_t matcher, matcher2;
	matcher.reset_rules(false);
	matcher.accept_superset(0x100, 0, true);
	matcher.deny_superset(0x100, 0x10000, false);
	matcher.deny_superset(0x100, 0x20000, false);
	matcher.deny_superset(0x200000, 0x400, false);
	damage_source_t source;
	source.velocity.set(0.0f, 0.0f, 0.0f);
	source.inflictor = this;
	source.attacker = sub_398a0();
	source.pos = pos;
	source.blast = true;
	source.radius = radius;
	spawn_search("s=%d?t=%d", sid, 2);
	entity_t *e;
	float dist;
	while ((e = spawn_search_get()) != 0) {
		if ((e->type & 2) && (e->type_user & 1) && e != this) {
			dist = sub_8bc30(pos, (object_e *)e, radius);
			if (dist < radius) {
				matcher.deny_ptr(e);
				if (sub_39430(pos, ((object_e *)e)->get_world_pos(), radius * 0.2f, &matcher)) {
					float hurt = (radius - dist) / radius * amount;
					if (e != skip)
						((class_137000 *)e)->vf_101(9, hurt, &source);
				}
				matcher.reset_ptr(e);
			}
		}
	}
	spawn_search_stop();
	spawn_search("s=%d?t=%d", sid, 0x100);
	while ((e = spawn_search_get()) != 0) {
		if ((e->type & 0x100) && (e->type & 4)) {
			vec3_t center;
			sub_39670((world_e *)e, pos, radius, &dist, &center);
			if (dist < radius) {
				matcher.deny_ptr(e);
				if (sub_39430(pos, center, radius * 0.2f, &matcher)) {
					float hurt = (radius - dist) / radius * amount;
					((object_e *)e)->damage(this, hurt);
				}
				matcher.reset_ptr(e);
			}
		}
	}
	spawn_search_stop();
}

// True if one of the points around the target can be seen.
bool class_12d858::sub_39430(vec3_t from, vec3_t to, float offset, tmatcher_t *matcher)
{
	if (!phys_ray_test(server, from, to, matcher, matcher))
		return true;
	if (!phys_ray_test(server, from, to + vec3_t(0.0f, offset, 0.0f), matcher, matcher))
		return true;
	if (!phys_ray_test(server, from, to + vec3_t(offset, 0.0f, 0.0f), matcher, matcher))
		return true;
	if (!phys_ray_test(server, from, to + vec3_t(0.0f, 0.0f, offset), matcher, matcher))
		return true;
	if (!phys_ray_test(server, from, to + vec3_t(0.0f, -offset, 0.0f), matcher, matcher))
		return true;
	if (!phys_ray_test(server, from, to + vec3_t(-offset, 0.0f, 0.0f), matcher, matcher))
		return true;
	return phys_ray_test(server, from, to + vec3_t(0.0f, 0.0f, -offset), matcher, matcher) ? false : true;
}

// Geometry of a world item as this function reads it; names ours.
struct world_mesh_t {
	char unk_0[40];
	vec3_t center;	// 0x28
};

struct world_meshes_t {
	unsigned int count;	// 0x0
	world_mesh_t *meshes[1];	// 0x4
};

bool class_12d858::sub_39670(world_e *map, vec3_t pos, float radius_limit, float *nearest, vec3_t *center)
{
	if (map && (map->type & 0x100) == 0x100) {
		*nearest = radius_limit + 1.0f;
		if (map->mesh_item) {
			map->mass.axial.inverse.mult_point(&pos);
			float radius = radius_limit + mass.bsphere.radius;
			if (pos.length_squared() > radius * radius)
				return true;
			c_item_t *item = map->mesh_item;
			if (!item)
				return true;
			world_meshes_t *data = (world_meshes_t *)item->get_mem_fix();
			if (!data)
				return true;
			for (unsigned int i = 0; i < data->count; i++) {
				world_mesh_t *mesh = data->meshes[i];
				if (mesh) {
					float dist = mesh->center.dist(pos);
					if (dist < *nearest)
						*nearest = dist;
				}
			}
			const bbox_t *box = &map->mass.bbox;
			*center = (box->min + box->max) * 0.5f;
			map->mass.axial.matrix.mult_point(center);
			map->mesh_item->unfix(1);
		}
	}
	return true;
}

bool class_12d858::sub_39860(entity_t *entity)
{
	if (entity) {
		for (int i = 0; i < 5; i++) {
			if (ignored[i].used && entity == ignored[i].entity)
				return true;
		}
	}
	return false;
}

class_137000 *class_12d858::sub_398a0()
{
	if (!shooter) {
		return this;
	} else {
		return shooter;
	}
}

void class_12d858::sub_398b0(colldesc_t *desc, vec3_t *normal)
{
	if (desc) {
		normal->set(desc->plane[0], desc->plane[1], desc->plane[2]);
		normal->normalize();
	}
}

// The player among the children of the shooter.
entity_base_t *class_12d858::sub_39920()
{
	if (shooter) {
		for (entity_base_t *e = shooter->child_list; e; e = e->next_in_context) {
			if ((e->type & 2) && (e->type_user & 0x8000))
				return e;
		}
	}
	return 0;
}

void class_12d858::vf_133(class_130c50 *new_weapon)
{
	if (weapon)
		weapon->sub_51040(this);
	weapon = new_weapon;
}

void class_12d858::sub_39980(class_137000 *new_shooter)
{
	if (shooter)
		shooter->sub_8bab0(this);
	shooter = new_shooter;
	if (shooter)
		shooter->sub_8ba80(this);
}

void class_12d858::vf_134(const vec3_t &velocity)
{
	apply_acceleration(velocity);
	cartes_2_ypr(&mass.c_rotation, velocity);
}

void class_12d858::apply_acceleration(const vec3_t &acceleration)
{
	actor_mover_e::apply_acceleration(acceleration);
	cartes_2_ypr(&mass.c_rotation, acceleration);
}

void class_12d858::store_user_state(void *file)
{
	int version = 1;
	actor_mover_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &mass.r_position, sizeof(vec3_t));
	vfs_write(file, &mass.c_rotation, sizeof(vec3_t));
	vfs_write(file, &mass.position_velocity, sizeof(vec3_t));
	vfs_write(file, &damage, 4);
	vfs_write(file, &damage_radius, 4);
	vfs_write(file, &field_bc8, 4);
}

void class_12d858::restore_user_state(void *file)
{
	int version;
	actor_mover_e::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &mass.r_position, sizeof(vec3_t));
	vfs_read(file, &mass.c_rotation, sizeof(vec3_t));
	vfs_read(file, &mass.position_velocity, sizeof(vec3_t));
	vfs_read(file, &damage, 4);
	vfs_read(file, &damage_radius, 4);
	vfs_read(file, &field_bc8, 4);
}

