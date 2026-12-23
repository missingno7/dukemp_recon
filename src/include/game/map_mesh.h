// Geometry of a map entity (c_item_t map_e::unk_a24), as far as the entities look at it. Names are ours.
#ifndef GAME_MAP_MESH_H
#define GAME_MAP_MESH_H
#include "game/game.h"

struct map_mesh_t {
	int unk_0;	// 0x0
	unsigned int max_dist;	// 0x4, not drawn farther away, 0: always
	int unk_8;	// 0x8
	c_item_t *shader;	// 0xc
	char unk_10[24];
	vec3_t center;	// 0x28
	float radius;	// 0x34
	char unk_38[12];
	vec3_t *normals;	// 0x44
	vec3_t *vertices;	// 0x48
	char unk_4c[4];
	unsigned int vertex_count;	// 0x50
	int unk_54;	// 0x54
	int flags;	// 0x58
};

struct map_model_t {
	unsigned int mesh_count;	// 0x0
	map_mesh_t *meshes[1];	// 0x4
};

struct map_shader_t {
	char unk_0[20];
	int material;	// 0x14
	int stage_count;	// 0x18
};

#endif
