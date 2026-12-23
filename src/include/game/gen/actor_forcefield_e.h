// actor_forcefield: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_FORCEFIELD_E_H
#define GAME_ACTOR_FORCEFIELD_E_H
#include "game/gen/class_137000.h"
#include "game/game_types.h"

class skmod_anim_data_t;
class skmod_anim_t;
class actor_player_e;

extern const char *classname_actor_forcefield;

// The curved shield that lights up where something hits the sphere. Name ours.
struct ff_mesh_t {	// size 0x1c
	vec3_t *xyz;	// 0x0
	int count;	// 0x4: vertices
	vec2_t *uv;	// 0x8
	unsigned short *indices;	// 0xc
	unsigned long *colors;	// 0x10
	int index_count;	// 0x14
	vec3_t *normals;	// 0x18
};

// One hit on the sphere, fades out; list actor_forcefield_e::hits. Name ours.
class ff_hit_t {	// size 0x14
public:
	vec3_t rotation;	// 0x4
	union {
		unsigned long color;	// 0x10
		unsigned char rgba[4];
	};
	ff_hit_t() { color = 0xffffffff; }
	virtual ~ff_hit_t() { }
};

class actor_forcefield_e : public class_137000 {	// size 0xf08
public:
	bool active;	// 0xa64
	skmod_model_t *model;	// 0xa68
	skmod_anim_data_t *anims[4];	// 0xa6c: open, idle, disband, crouch
	skmod_anim_t *anim;	// 0xa7c
	int anim_state;	// 0xa80: 0 none, 1 opens, 2 idle, 3 disbands
	snd_element_t *loop_sound;	// 0xa84
	snd_element_t *hit_sounds[3];	// 0xa88
	int trail_bones[3];	// 0xa94
	sprite_t trails[3][8];	// 0xaa0
	c_item_t *trail_shader;	// 0xec0
	float trail_delay[3];	// 0xec4
	skmod_anim_t *crouch_anim;	// 0xed0
	ff_mesh_t hit_mesh;	// 0xed4
	c_item_t *hit_shader;	// 0xef0
	vptrlist_t hits;	// 0xef4: ff_hit_t
	actor_forcefield_e();
	virtual ~actor_forcefield_e();
	virtual const char *get_classname() { return classname_actor_forcefield; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	void update_trails();	// 0x696c0
	void add_hit(vec3_t *rotation);	// 0x698a0
	void fade_hits();	// 0x69930
	void build_mesh(ff_mesh_t *mesh, float radius, int n, float size);	// 0x69ac0
	void draw_hit(ff_mesh_t *mesh, c_item_t *shader, const vec3_t &rotation, unsigned long color);	// 0x69d70
};

#endif
