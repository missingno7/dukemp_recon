// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/wave_effector_e.h"
#include "pmd/engine_inline.h"
#include "game/map_resources.h"
#include "game/map_streams.h"
#include "p3/p3_collide.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <string.h>

const char *classname_wave_effector = "wave_effector";

static const char *enum_axis[] = { "x axis", (const char *)0, "y axis", (const char *)1, "z axis", (const char *)2, 0 };
static float def_wave_amplitude = 5.0f;
static float def_wave_frequency = 3.0f;
static float def_wave_length = 30.0f;
static int def_axis = 1;
static float def_wave_phase = 0.0f;
static const bool def_outside_lit = true;

evalue_def_t wave_effector_e::evd_wave_amplitude = { class_145ea0::last_evalue_def(), "wave_amplitude", 0, &def_wave_amplitude, ET_REAL, 0x2, 4, 2, offsetof(wave_effector_e, wave_amplitude), -1, offsetof(wave_effector_e, wave_count), 0, ME_REAL, 0 };
evalue_def_t wave_effector_e::evd_wave_frequency = { &wave_effector_e::evd_wave_amplitude, "wave_frequency", 0, &def_wave_frequency, ET_REAL, 0x2, 4, 2, offsetof(wave_effector_e, wave_frequency), -1, offsetof(wave_effector_e, wave_frequency_count), 0, ME_REAL, 0 };
evalue_def_t wave_effector_e::evd_wave_length = { &wave_effector_e::evd_wave_frequency, "wave_length", 0, &def_wave_length, ET_REAL, 0x2, 4, 2, offsetof(wave_effector_e, wave_length), -1, offsetof(wave_effector_e, wave_length_count), 0, ME_REAL, 0 };
evalue_def_t wave_effector_e::evd_wave_phase = { &wave_effector_e::evd_wave_length, "wave_phase", 0, &def_wave_phase, ET_REAL, 0x2, 4, 2, offsetof(wave_effector_e, wave_phase), -1, offsetof(wave_effector_e, wave_phase_count), 0, ME_REAL, 0 };
evalue_def_t wave_effector_e::evd_axis = { &wave_effector_e::evd_wave_phase, "axis", 0, &def_axis, ET_ENUM, 0x2, sizeof(int), 2, offsetof(wave_effector_e, axis), -1, offsetof(wave_effector_e, axis_count), 0, ME_INT, (void *)enum_axis };
evalue_def_t wave_effector_e::evd_outside_lit = { &wave_effector_e::evd_axis, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(wave_effector_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t wave_effector_e::evd_waves = { &wave_effector_e::evd_axis, "waves", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"wave_amplitude wave_frequency wave_length wave_phase axis" };

wave_effector_e::wave_effector_e()
{
	type |= 0x200000;
	vertices = 0;
	wave_amplitude = 0;
	wave_count = 0;
	wave_frequency = 0;
	wave_frequency_count = 0;
	wave_length = 0;
	wave_length_count = 0;
	wave_phase = 0;
	wave_phase_count = 0;
	axis = 0;
	axis_count = 0;
	visible = 0;
	outside_lit = true;
	mass.physics = 1;
}

wave_effector_e::~wave_effector_e()
{
}

void wave_effector_e::init()
{
	object_e::init();
	if (mesh_item) {
		mesh_table_t *table = (mesh_table_t *)mesh_item->get_mem_fix();
		if (table) {
			vertices = (vec3_t **)mem_sys_alloc(table->count * sizeof(vec3_t *));
			memset(vertices, 0, table->count * sizeof(vec3_t *));
			for (int i = 0; i < (int)table->count; i++) {
				mesh_t *mesh = table->meshes[i];
				if (mesh) {
					vertices[i] = (vec3_t *)mem_sys_alloc(mesh->vertex_count * sizeof(vec3_t));
					memcpy(vertices[i], mesh->vertices, mesh->vertex_count * sizeof(vec3_t));
				}
			}
			for (int j = 0; j < wave_count; j++) {
				if (wave_phase_count > j)
					waves.add_plane(wave_amplitude[j], wave_frequency[j], wave_length[j], axis[j], wave_phase[j]);
				else
					waves.add_plane(wave_amplitude[j], wave_frequency[j], wave_length[j], axis[j], 0.0f);
			}
			mesh_item->unfix(1);
		}
	}
}

void wave_effector_e::post_init()
{
	object_e::post_init();
	if (mesh_item) {
		mesh_table_t *table = (mesh_table_t *)mesh_item->get_mem_fix();
		if (table) {
			visible = (bool *)mem_sys_alloc(table->count * sizeof(bool));
			mesh_item->unfix(1);
		}
	}
}

void wave_effector_e::destroy()
{
	mesh_table_t *table = 0;
	if (vertices && mesh_item) {
		table = (mesh_table_t *)mesh_item->get_mem_fix();
		if (table) {
			for (int i = 0; i < (int)table->count; i++)
				mem_sys_free(vertices[i]);
		}
	}
	mem_sys_free(vertices);
	mem_sys_free(visible);
	if (table)
		mesh_item->unfix(1);
	map_e::destroy();
}

void wave_effector_e::handler()
{
	class_145ea0::handler();
	if (mesh_item) {
		mesh_table_t *table = (mesh_table_t *)mesh_item->get_mem_fix();
		if (table) {
			for (int i = 0; i < (int)table->count; i++) {
				if (visible[i]) {
					mesh_t *mesh = table->meshes[i];
					if (mesh) {
						waves.apply((float)server->loc_time, vertices[i], mesh->vertices, mesh->vertex_count, 99999.0f);
					}
				}
			}
			mesh_item->unfix(1);
		}
	}
}

void wave_effector_e::vf_103(mesh_t *mesh, rpacket_t *packet)
{
	packet->desc = mesh->copy_lmap ? &vertex_lmap_desc : &vertex_desc;
}

void wave_effector_e::draw(const vec3_t &pos)
{
	update_transforms();
	if (mesh_item) {
		mesh_table_t *table = (mesh_table_t *)mesh_item->get_mem_fix();
		if (table) {
			rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
			for (int i = 0; i < (int)table->count; i++) {
				mesh_t *mesh = table->meshes[i];
				if (mesh) {
					if (mesh->max_dist)
						visible[i] = rend_sphere_visible_dist(mesh->center, mesh->radius, mesh->max_dist);
					else
						visible[i] = rend_sphere_visible(mesh->center, mesh->radius);
				}
			}
			rend_pop();
			mesh_item->unfix(1);
			map_e::draw(pos);
		}
	}
}
