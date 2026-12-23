// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include <math.h>
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/game_material.h"
#include "game/game_types.h"
#include "game/gen/actor_camera_e.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/class_137378.h"
#include "game/gen/class_138490.h"
#include "game/gen/game_module_t.h"
#include "plugins/p3_inl.h"

int class_137378::vf_137(int a1, int a2)
{
	return a2;
}

class_137378::~class_137378()
{
}

class_137378::class_137378()
{
	type_user |= 0x10;
	strcpy(name, "actor_game_fielder");
	mass.physics = 1;
	mass.steady = 0;
	field_b70 = false;
	field_b60 = 0.0f;
	field_b64 = 1.0f;
	field_b68 = 0;
	field_b6c = 0;
	field_b71 = false;
	field_b74 = 0.0f;
	sub_8d8c0();
	have_pre_draw = 1;
	field_b58 = 0;
	field_b5c = 0;
	field_b54 = 0;
	field_b78 = 0.0f;
	field_b1c = true;
	field_b50 = 1.0f;
}

void class_137378::sub_8d8c0()
{
	field_b2c.set(0.0f, 0.0f, 0.0f);
	field_b38.set(0.0f, 0.0f, 0.0f);
	field_b44.set(0.0f, 0.0f, 0.0f);
	field_b58 = -3;
	field_b5c = -3;
	field_b20 = 0;
	field_b24 = 0;
	field_b28 = 0;
}

void class_137378::c_handler()
{
	actor_mover_e::c_handler();
	vf_141();
	check_ground();
	vf_140();
}

void class_137378::init()
{
	actor_mover_e::init();
	sub_8d8c0();
	vf_140();
}

void class_137378::destroy()
{
	actor_model_e::destroy();
	if (field_b68) {
		decal_remove_single(server, field_b68);
	}
	field_b68 = 0;
	if (field_b6c) {
		decal_remove_single(server, field_b6c);
	}
	field_b6c = 0;
}

void class_137378::physics()
{
	actor_mover_e::physics();
}

void class_137378::draw(const vec3_t &a1)
{
	actor_mover_e::draw(a1);
	if (rend_sphere_visible(get_world_pos(), mass.bsphere.radius * 3.0f)) {
		field_b71 = true;
		field_b74 = (float)server->loc_time;
	}
	if ((float)server->loc_time - field_b74 > 10.0)
		field_b71 = false;
}

void class_137378::check_ground()
{
	if (field_b71) {
		actor_mover_e::check_ground();
	} else {
		on_ground = true;
	}
}

void class_137378::vf_141()
{
	if (field_b68) {
		decal_remove_single(server, field_b68);
	}
	field_b68 = 0;
	if (field_b6c) {
		decal_remove_single(server, field_b6c);
	}
	field_b6c = 0;
}

void class_137378::vf_142()
{
	tmatcher_t match;
	game_material_t *ground = 0;
	static cvar_t *shadows = cvar_get("g_shadows");
	if (field_b68)
		decal_remove_single(server, field_b68);
	field_b68 = 0;
	if (field_b6c)
		decal_remove_single(server, field_b6c);
	field_b6c = 0;
	if (game_module->sub_e8030() <= 0)
		return;
	if (shadows && v_atoi(shadows->value) && field_b71 && model_enabled && field_b60 > 0.0f && draw_enabled) {
		vec3_t from, to;
		from = get_world_pos() - vec3_t(0.0f, mass.dimensions[1], 0.0f);
		to = from - vec3_t(0.0f, 125.0f, 0.0f);
		decal_params_t params;
		params.color_1 = ((char)(field_b64 * 255.0f) << 24) | 0xffffff;
		params.color_2 = 0xffffff;
		params.width = field_b60;
		params.height = field_b60 * 1.5f;
		params.up.set(0.0f, 1.0f, 0.0f);
		params.field_14 = 60.0f;
		params.field_24 = 0.75f;
		game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
		match.reset_rules(false);
		match.accept_any(0x100, 0, true);
		match.deny_superset(0x100, 0x10000, false);
		match.deny_superset(0x100, 0x20000, false);
		field_b68 = (int)decal_place(server, from, to, &match, vf_139(), &params, 0, -1.0f);
		from = get_world_pos() + vec3_t(0.0f, mass.dimensions[1], 0.0f);
		to = from - vec3_t(0.0f, mass.dimensions[1] * 2.0f, 0.0f);
		match.reset_rules(false);
		match.accept_superset(0x200000, 0x400, true);
		colldesc_t *hit = phys_ray_test(server, from, to, &match, &match);
		if (hit) {
			vdatalist_t *history = phys_collide_history(server);
			if (history) {
				for (vdatalist_t::node_t *node = history->get_first(); node && !ground; node = history->get_next(node)) {
					colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(node);
					if (desc->entity && (desc->entity->type & 0x100))
						ground = (game_material_t *)material_get_data(desc->material_idx);
				}
			}
			int *materials = (int *)mem_sys_alloc(params.no_decal_count * sizeof(int));
			memcpy(materials, params.no_decal_materials, params.no_decal_count * sizeof(int));
			for (int i = 0; i < params.no_decal_count; i++) {
				if (params.no_decal_materials[i] == ground->index)
					materials[i] = -1;
			}
			params.no_decal_materials = materials;
			if (ground->surface_decal.get_length() > 0)
				field_b6c = (int)decal_place(server, from, to, &match, ground->surface_decal.get_text(), &params, 0, -1.0f);
			mem_sys_free(materials);
		}
	}
}

void class_137378::pre_draw()
{
	entity_t::pre_draw();
	if (field_b60 > 0.0f && model_enabled && draw_enabled) {
		vf_142();
	}
}

void class_137378::vf_140()
{
	if (field_b1c && !field_a14) {
		update_transforms();
		get_world_pos();
		int moved = (field_b38 - mass.r_position).length_squared() > 0.0001;
		int turned = (field_b44 - mass.c_rotation).length_squared() > 1.0f;
		if ((moved || turned || !field_b20) && field_b1c) {
			vf_132();
			vf_133();
			field_b38 = mass.r_position;
			field_b44 = mass.c_rotation;
		}
	}
}

void class_137378::vf_132()
{
	class_138490 *found = 0, *candidate = 0;
	int count = 0;
	float best;
	bool outside = false;
	class_138490 *track;
	vec3_t pos;
	field_b24 = field_b20;
	if (field_b1c) {
		if (!field_b20 || field_b20->vf_112() != 2) {
			spawn_search("s=%d?t=%d?Y=%d", sid, 0x20, 1);
			for (track = (class_138490 *)spawn_search_get(); track; track = (class_138490 *)spawn_search_get()) {
				bool inside = track->vf_122(this, 0, 0, &outside);
				if (track->area_active.value && inside && !outside) {
					candidate = track;
					count++;
					if (track->vf_110(this)) {
						found = track;
						if (track == field_b20)
							break;
					}
				}
			}
			spawn_search_stop();
		}
		if (!found) {
			if (field_b20)
				return;
			if (count == 1 && candidate) {
				found = candidate;
			} else {
				spawn_search("s=%d?t=%d?Y=%d", sid, 0x20, 1);
				for (track = (class_138490 *)spawn_search_get(); track; track = (class_138490 *)spawn_search_get()) {
					bool inside = track->vf_122(this, 0, 0, &outside);
					if (track->area_active.value && inside && !outside) {
						pos = mass.r_position;
						track->vf_123(&pos);
						float dist = pos.dist_squared(mass.r_position);
						if (!found || dist < best) {
							best = dist;
							found = track;
						}
					}
				}
				spawn_search_stop();
			}
		}
		if (found) {
			if (field_b20 != found) {
				field_b58 = -3;
				field_b5c = -3;
			}
			field_b20 = found;
		}
	}
}

void class_137378::vf_133()
{
	if (field_b20 && field_b1c)
		field_b20->vf_116(this);
}

void class_137378::touch(colldesc_t *a1)
{
	actor_mover_e::touch(a1);
	if (a1->field_34)
		field_b70 = true;
}

void class_137378::clip_delta(vec3_t *a1)
{
	bool stopped = false;
	if (field_b1c && field_b20) {
		vec3_t size = mass.dimensions;
		vec3_t delta, wanted;
		wanted = delta = *a1;
		field_b20->vf_113(this, &delta);
		if (field_b70 && (delta[0] != 0.0f || delta[2] != 0.0f)) {
			if (fabs(delta[0] - wanted[0]) > 0.0 || fabs(delta[2] - wanted[2]) > 0.0) {
				int i = 0;
				vec3_t pos = get_world_pos();
				pos[1] -= mass.dimensions_yred;
				if (mass.dimensions_yred > 0.0f && (type_user & 0x100))
					size[1] -= mass.dimensions_yred;
				vec3_t to, way;
				to = pos + delta;
				while (i++ < 5 && pos.length_squared() > 0.0001 && (pos - to).length_squared() > 0.0001) {
					colldesc_t *desc = phys_bound_test(server, pos, to, size, &mass.stop_matcher, &mass.stop_matcher);
					if (!desc)
						break;
					way = desc->local_pos - pos;
					way[1] = 0.0f;
					float length = way.length() - 0.05f;
					if (length > 0.05f) {
						way.normalize();
						way *= length;
					} else {
						way.reset();
						stopped = true;
					}
					vec3_t old;
					old = delta;
					if (delta[0] != wanted[0])
						delta[0] = way[0];
					if (delta[2] != wanted[2])
						delta[2] = way[2];
					if (old[0] == delta[0] && old[2] == delta[2])
						i = 6;
					field_b20->vf_113(this, &delta);
					to = pos + delta;
				}
				field_b20->vf_113(this, &delta);
				if (i >= 6 || stopped) {
					vf_131();
					delta[0] = delta[2] = 0.0f;
				}
			}
			field_b70 = false;
		}
		*a1 = delta;
	}
}

void class_137378::vf_131()
{
	mass.position_velocity[0] = 0.0f;
	mass.position_velocity[1] = 0.0f;
	mass.position_velocity[2] = 0.0f;
}

void class_137378::vf_135(vec3_t *a1)
{
	*a1 = mass.c_rotation;
	ypr_2_cartes(a1, *a1);
}

void class_137378::vf_136(vec3_t *a1)
{
	*a1 = mass.r_position;
}

void class_137378::vf_134(const vec3_t &a1, const vec3_t &a2)
{
	vec3_t velocity = mass.position_velocity;
	mass.r_position = a1 + vec3_t(0.0f, 0.01f, 0.0f);
	mass.c_rotation = a2;
	velocity.negate();
	apply_acceleration(velocity);
	set_transforms_dirty();
	field_b44 = a2;
	field_b58 = -1;
	field_b5c = -1;
	field_b24 = 0;
	field_b28 = 0;
	field_b20 = 0;
	vf_140();
	actor_camera_e *camera = game_module->sub_e70e0(server);
	if (camera && (camera->type & 2) && (camera->type_user & 0x200) && camera->field_b34 == this)
		camera->sub_8cc80(this);
}

void class_137378::vf_99(camera_shot_t *a1)
{
	if (field_b20)
		field_b20->vf_119(this, a1);
}

void class_137378::vf_95()
{
	field_b1d = field_b1c;
	field_b1c = false;
	actor_mover_e::vf_95();
}

void class_137378::vf_96()
{
	field_b1c = field_b1d;
	actor_mover_e::vf_96();
}

int class_137378::vf_138(int a1)
{
	return 0;
}
void class_137378::sub_8e900(const vec3_t &pos, const vec3_t &dir, colldesc_t *desc)
{
	vec3_t origin, vector;
	game_material_t *material = 0;
	mass.axial.matrix.mult_point(&origin, pos);
	mass.axial.matrix.mult_vector(&vector, dir);
	vec3_t from, to, hit;
	from = origin;
	to = origin - vec3_t(0.0f, mass.dimensions[1], 0.0f);
	if (!desc) {
		if (phys_ray_collide(server, from, to, &hit, &mass.stop_matcher, &mass.coll_matcher)) {
			vdatalist_t *history = phys_collide_history(server);
			if (history) {
				for (vdatalist_t::node_t *node = history->get_first(); node && !material; node = history->get_next(node)) {
					desc = (colldesc_t *)vdatalist_t::get_data(node);
					if (desc->entity && (desc->entity->type & 0x100))
						material = (game_material_t *)material_get_data(desc->material_idx);
				}
			}
		}
	} else if (desc->entity && (desc->entity->type & 0x100)) {
		material = (game_material_t *)material_get_data(desc->material_idx);
	}
	if (material) {
		object_e *dust = (object_e *)game_module->sub_e90e0(server, material->dust_script.get_text(), 0);
		if (dust) {
			dust->mass.r_position = origin;
			cartes_2_ypr(&dust->mass.c_rotation, vector);
		}
	}
}

void class_137378::store_user_state(void *a1)
{
	int version = 1;
	actor_mover_e::store_user_state(a1);
	vfs_write(a1, &version, sizeof(version));
	vfs_write(a1, &field_b1c, sizeof(field_b1c));
	vfs_write(a1, &field_b60, sizeof(field_b60));
	vfs_write(a1, &field_b64, sizeof(field_b64));
	vfs_write(a1, &field_b71, sizeof(field_b71));
	vfs_write(a1, &field_b38, sizeof(field_b38));
}


void class_137378::restore_user_state(void *a1)
{
	int version;
	actor_mover_e::restore_user_state(a1);
	vfs_read(a1, &version, sizeof(version));
	vfs_read(a1, &field_b1c, sizeof(field_b1c));
	vfs_read(a1, &field_b60, sizeof(field_b60));
	vfs_read(a1, &field_b64, sizeof(field_b64));
	vfs_read(a1, &field_b71, sizeof(field_b71));
	vfs_read(a1, &field_b38, sizeof(field_b38));
}
