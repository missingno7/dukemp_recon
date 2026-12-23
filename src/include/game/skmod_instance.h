#ifndef GAME_SKMOD_INSTANCE_H
#define GAME_SKMOD_INSTANCE_H
#include "p3/p3_math.h"
#include "p3/if_ci.h"

// Memory of a model instance of skmod.dll as this module reads it; names ours.
class model_inst_t {
public:
	char unk_0[256];
	int part_count;	// 0x100
	char unk_104[16];
	int *vertex_counts;	// 0x114
	int *index_counts;	// 0x118
	char unk_11c[8];
	vec2_t **texcoords;	// 0x124
	char unk_128[8];
	c_item_t **shaders;	// 0x130
};

#endif
