// Particles of projectiles, dissolving monsters and debris: a plain object inside its owner. Layout from 0xc6330..0xc8090
// of duke_base; all names are ours.
#ifndef GAME_PARTICLE_SYSTEM_H
#define GAME_PARTICLE_SYSTEM_H
#include "game/game.h"
#include "p3/if_ci.h"

struct psys_particle_t {	// size 0x94
	vec3_t position;	// 0x0
	unsigned long color;	// 0xc
	float size;	// 0x10
	float rotation;	// 0x14
	vec2_t uv_min;	// 0x18
	vec2_t uv_max;	// 0x20
	psys_particle_t *prev;	// 0x28
	psys_particle_t *next;	// 0x2c
	vec3_t velocity;	// 0x30
	bool gravity;	// 0x3c
	float life;	// 0x40
	float shrink;	// 0x44
	int additive;	// 0x48
	float alpha;	// 0x4c
	float fade;	// 0x50
	float spin;	// 0x54
	int field_58;	// 0x58
	float trail_delay;	// 0x5c
	vec3_t trail_position;	// 0x60
	int is_trail;	// 0x6c
	int collision;	// 0x70, 1..4
	int trail;	// 0x74, 1 or 2
	int field_78;	// 0x78
	int field_7c;	// 0x7c
	char unk_80[12];
	bool stopped;	// 0x8c
	int field_90;	// 0x90
};

// Copy of one part of a skeletal model
struct psys_mesh_part_t {	// size 0x1c
	int shader;	// 0x0
	int index;	// 0x4
	void *data;	// 0x8
	int vertex_count;	// 0xc
	int index_count;	// 0x10
	int size;	// 0x14
	psys_mesh_part_t *next;	// 0x18
};

struct psys_mesh_t {	// size 0x20
	bool used;	// 0x0
	char unk_4[16];
	c_item_t *item;	// 0x14
	psys_mesh_part_t *parts;	// 0x18
	int field_1c;	// 0x1c
};

class particle_system_t {	// size 0x2c8
public:
	int field_0;	// 0x0
	vec3_t gravity;	// 0x4
	float radius_squared;	// 0x10
	vec3_t origin;	// 0x14
	int field_20;	// 0x20
	psys_particle_t *first;	// 0x24
	psys_mesh_t meshes[6];	// 0x28
	unsigned long color;	// 0xe8
	tmatcher_t stop_matcher;	// 0xec
	tmatcher_t coll_matcher;	// 0x110
	char unk_134[336];
	int field_284;	// 0x284
	char unk_288[12];
	psys_particle_t *particles;	// 0x294
	int max_particles;	// 0x298
	int used;	// 0x29c
	psys_particle_t *unused;	// 0x2a0
	int field_2a4;	// 0x2a4
	bool field_2a8;	// 0x2a8
	int count;	// 0x2ac
	int field_2b0;	// 0x2b0
	vec3_t center;	// 0x2b4
	entity_proc_t *server;	// 0x2c0
	float frame_time;	// 0x2c4
	void sub_c6470(entity_proc_t *server);
	psys_particle_t *sub_c6690();
	void sub_c6710(psys_particle_t *particle);
	void sub_c6750(psys_particle_t *particle);
	void sub_c6970(psys_particle_t *particle);
	void sub_c6a60();
	void sub_c6d40(vec3_t *velocity);
	void sub_c6d90(psys_particle_t *particle);
	void sub_c6e70(psys_particle_t *particle);
	void sub_c7110(psys_particle_t *particle);
	void sub_c71f0(psys_particle_t *particle);
	void sub_c75f0(const vec3_t &position);
	bool sub_c7630();
	void sub_c76a0(psys_mesh_t *mesh);
	void sub_c78d0();
};

#endif
