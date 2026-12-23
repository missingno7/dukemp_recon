// Contents of the mesh item of a world_e (world_e::mesh_item). Only the fields that duke_base reads; names ours.
#ifndef GAME_WORLD_MESH_H
#define GAME_WORLD_MESH_H
#include "p3/p3_math.h"

#define WMF_PLANAR 4	// all faces lie in one plane

struct world_mesh_t {
	int unk_0[3];
	void *unk_c[2];
	int unk_14;
	vec4_t plane;	// 0x18
	vec3_t center;	// 0x28
	float radius;	// 0x34
	void *unk_38[6];
	int unk_50[2];
	unsigned int flags;	// 0x58
};

struct world_meshes_t {
	unsigned int count;	// 0x0
	world_mesh_t *meshes[1];	// 0x4
};

#endif
