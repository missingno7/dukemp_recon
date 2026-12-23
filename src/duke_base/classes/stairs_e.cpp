// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/stairs_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include "pmd/engine_inline.h"

const char *classname_stairs = "stairs";

static const bool def_outside_lit = true;

evalue_def_t stairs_e::evd_outside_lit = { class_145ea0::last_evalue_def(), "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(stairs_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

stairs_e::stairs_e()
{
	type |= 0x200000;
	type_user |= 0x40;
	mass.physics = 1;
	outside_lit = true;
}

stairs_e::~stairs_e()
{
}

void stairs_e::init()
{
	object_e::init();
	sub_c2c40();
}

// Geometry of a world item as this function reads it; names ours.
#define EXTEND_LO(d, v) do { (d) = V_MIN(d, v); } while (0)
#define EXTEND_HI(d, v) do { (d) = V_MAX(d, v); } while (0)
struct world_vertex_t { float x, y, z; };
struct world_mesh_t {
	int unk_0[3];	// see mesh_t in p3/p3_mesh.h
	void *unk_c[2];
	int unk_14[9];
	void *unk_38[4];
	world_vertex_t *vertices;	// 0x48
	void *unk_4c;	// 0x4c
	int vertex_count;	// 0x50
};

struct world_meshes_t {
	unsigned int count;	// 0x0
	world_mesh_t *meshes[1];	// 0x4
};

// Bounding box of all vertices
void stairs_e::sub_c2c40()
{
	vec3_t lo(0.0f, 0.0f, 0.0f);
	vec3_t hi(0.0f, 0.0f, 0.0f);
	c_item_t *item = mesh_item;
	if (item) {
		world_meshes_t *data = (world_meshes_t *)item->get_mem_fix();
		if (!data)
			return;
		unsigned int count = data->count;
		for (unsigned int i = 0; i < count; i++) {
			world_mesh_t *mesh = data->meshes[i];
			if (mesh) {
				for (int j = 0; j < mesh->vertex_count; j++) {
					EXTEND_LO(lo[0], mesh->vertices[j].x);
					EXTEND_LO(lo[1], mesh->vertices[j].y);
					EXTEND_LO(lo[2], mesh->vertices[j].z);
					EXTEND_HI(hi[0], mesh->vertices[j].x);
					EXTEND_HI(hi[1], mesh->vertices[j].y);
					EXTEND_HI(hi[2], mesh->vertices[j].z);
				}
			}
		}
		mesh_item->unfix(1);
	}
	mass.bbox.set(lo, hi);
	mass.bbox.expand();
}
