// actor_proj_gray: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_GRAY_E_H
#define GAME_ACTOR_PROJ_GRAY_E_H
#include "game/gen/class_12da78.h"
#include "game/particle_system.h"

// One of the two strips of the ray; two waves run along it. Begins like mduke_ray_mesh_t. Names ours.
struct gray_ray_mesh_t {	// size 0x54
	int segments;	// 0x0
	vec3_t *points;	// 0x4
	vec3_t *waved;	// 0x8
	int vertex_count;	// 0xc
	vec2_t *uvs;	// 0x10
	unsigned short *indices;	// 0x14
	unsigned long *colors;	// 0x18
	int index_count;	// 0x1c
	vec3_t *normals;	// 0x20, never filled
	int field_24;	// 0x24
	float width;	// 0x28
	float spacing;	// 0x2c
	float phase_1;	// 0x30
	float speed_1;	// 0x34
	float height_1;	// 0x38
	float field_3c;	// 0x3c
	float step_1;	// 0x40, phase between two segments
	float phase_2;	// 0x44
	float speed_2;	// 0x48
	float height_2;	// 0x4c
	float step_2;	// 0x50
};

// A glow of two triangles at one end of the ray; name ours
struct gray_glow_t {	// size 0x98
	c_item_t *shader;	// 0x0
	vec3_t pos[6];	// 0x4
	vec2_t uv[6];	// 0x4c
	unsigned long color[6];	// 0x7c
	bool visible;	// 0x94
};

class actor_weap_gray_e;

extern const char *classname_actor_proj_gray;

class actor_proj_gray_e : public class_12da78 {	// size 0x10dc
public:
	vec3_t field_bd4;	// 0xbd4: start, set by the weapon (0x56710)
	vec3_t field_be0;	// 0xbe0: start in the plane of the player
	vec3_t field_bec;	// 0xbec: direction
	bool active;	// 0xbf8
	bool active_changed;	// 0xbf9
	vec3_t ray_start;	// 0xbfc
	vec3_t ray_end;	// 0xc08
	actor_weap_gray_e *weapon;	// 0xc14
	gray_ray_mesh_t meshes[2];	// 0xc18
	c_item_t *ray_shaders[2];	// 0xcc0
	float max_length;	// 0xcc8
	float field_ccc;	// 0xccc
	float next_damage_time;	// 0xcd0
	gray_glow_t start_glow;	// 0xcd4
	gray_glow_t end_glow;	// 0xd6c, where the ray hits something
	snd_element_t *hit_sound;	// 0xe04
	float next_hit_particle;	// 0xe08
	float next_particle;	// 0xe0c
	float field_e10;	// 0xe10, a third time, only advanced
	particle_system_t particles;	// 0xe14
	actor_proj_gray_e();
	virtual ~actor_proj_gray_e();
	virtual const char *get_classname() { return classname_actor_proj_gray; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_136();	// slot 136, traces the ray and does the damage
	virtual void vf_137();	// slot 137, drips from the muzzle while idle
	void init_meshes();	// 0x414e0
	void sub_42770(bool on);
	void shock(entity_t *target);	// 0x42790
};

#endif
