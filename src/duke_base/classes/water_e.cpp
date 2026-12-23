// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/water_e.h"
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

const char *classname_water = "water";

static const bool def_outside_lit = true;
static float def_wave_amplitude = 3.0f;
static float def_wave_frequency = 2.0f;
static float def_wave_length = 30.0f;

evalue_def_t water_e::evd_wave_amplitude = { class_145ea0::last_evalue_def(), "wave_amplitude", 0, &def_wave_amplitude, ET_REAL, 0x0, 4, -1, offsetof(water_e, wave_amplitude), -1, -1, 0, ME_REAL, 0 };
evalue_def_t water_e::evd_wave_frequency = { &water_e::evd_wave_amplitude, "wave_frequency", 0, &def_wave_frequency, ET_REAL, 0x0, 4, -1, offsetof(water_e, wave_frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t water_e::evd_wave_length = { &water_e::evd_wave_frequency, "wave_length", 0, &def_wave_length, ET_REAL, 0x0, 4, -1, offsetof(water_e, wave_length), -1, -1, 0, ME_REAL, 0 };
evalue_def_t water_e::evd_outside_lit = { &water_e::evd_wave_length, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(water_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

water_e::water_e()
{
	type |= 0x200000;
	type_user |= 0x400;
	outside_lit = true;
	mass.physics = 1;
	vertices = 0;
	wave_amplitude = def_wave_amplitude;
	wave_frequency = def_wave_frequency;
	wave_length = def_wave_length;
	visible = 0;
}

water_e::~water_e()
{
}

void water_e::init()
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
			waves.add_plane(wave_amplitude, wave_frequency, wave_length, 1, 0.0f);
			mesh_item->unfix(1);
		}
	}
}

void water_e::post_init()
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

void water_e::destroy()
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

void water_e::handler()
{
	bool moved = false;
	class_145ea0::handler();
	if (mesh_item) {
		mesh_table_t *table = (mesh_table_t *)mesh_item->get_mem_fix();
		if (table) {
			for (int i = 0; i < (int)table->count; i++) {
				if (visible[i]) {
					mesh_t *mesh = table->meshes[i];
					if (mesh) {
						waves.apply((float)server->loc_time, vertices[i], mesh->vertices, mesh->vertex_count, 99999.0f);
						moved = true;
					}
				}
			}
			mesh_item->unfix(1);
			if (moved)
				update_boxes(0);
		}
	}
}

// Sets the box of a node from its triangles or from the boxes of its two children; without a node it starts at the root.
void water_e::update_boxes(box_node_t *node)
{
	if (!node) {
		if (box_item) {
			node = (box_node_t *)box_item->get_mem_fix();
			if (node) {
				update_boxes(node);
				box_item->unfix(1);
			}
		}
		return;
	}
	if (!node->front) {
		node->min.set(KDOP_MAX, KDOP_MAX, KDOP_MAX);
		node->max.set(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
		const unsigned int *triangles = node->triangles;
		unsigned int count = node->count;
		for (unsigned int i = 0; i < count; i++) {
			const vec3_t *points[3];
			int material;
			get_triangle(triangles[i], &points[0], &points[1], &points[2], &material);
			for (int j = 0; j < 3; j++) {
				node->min.minimum(*points[j]);
				node->max.maximum(*points[j]);
			}
		}
	} else {
		update_boxes(node->front);
		update_boxes(node->back);
		node->min = node->front->min;
		node->min.minimum(node->back->min);
		node->max = node->front->max;
		node->max.maximum(node->back->max);
	}
}

void water_e::vf_103(mesh_t *mesh, rpacket_t *packet)
{
	packet->desc = mesh->copy_lmap ? &vertex_lmap_desc : &vertex_desc;
}

void water_e::draw(const vec3_t &pos)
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
