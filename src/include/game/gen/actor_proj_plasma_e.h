// actor_proj_plasma: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_PLASMA_E_H
#define GAME_ACTOR_PROJ_PLASMA_E_H
#include "game/gen/class_12da78.h"
#include "game/electric_finger.h"
#include "game/game_types.h"

class object_e;

// A square of two triangles that faces the camera. Name ours; laid out as glopp_quad_t.
struct plasma_quad_t {	// size 0xdc
	vec3_t shape[6];	// 0x0
	vec3_t pos[6];	// 0x48, the shape in its present size
	vec2_t uv[6];	// 0x90
	unsigned long color[6];	// 0xc0
	c_item_t *shader;	// 0xd8
};

// A glow that grows and fades. Name ours.
struct plasma_flash_t {	// size 0xf8
	plasma_quad_t quad;	// 0x0
	vec3_t position;	// 0xdc
	float size;	// 0xe8
	float field_ec;	// 0xec
	float field_f0;	// 0xf0
	float alpha;	// 0xf4
};

extern const char *classname_actor_proj_plasma;

// One of the lightning bolts thrown around the ball, with the flash where it ends. All names are ours.
struct plasma_finger_t {	// size 0x4e0
	electric_finger_t finger;	// 0x0
	plasma_flash_t flash;	// 0x394
	char unk_48c[20];
	vec3_t hit_point;	// 0x4a0
	vec3_t hit_angles;	// 0x4ac, the way the flash faces
	bool active;	// 0x4b8
	bool flash_on;	// 0x4b9
	vec3_t angles;	// 0x4bc
	char unk_4c8[16];
	double next_spark_time;	// 0x4d8
};

class actor_proj_plasma_e : public class_12da78 {	// size 0x27d8
public:
	float scale;	// 0xbd4
	snd_element_t *sound;	// 0xbd8, loop
	bool exploded;	// 0xbdc
	int stage;	// 0xbe0: 0 flying, 1 exploding, 2 the heat fades, 3 done
	c_item_t *particle_shader;	// 0xbe4
	plasma_quad_t core;	// 0xbe8, of the explosion
	vec3_t core_position;	// 0xcc4
	float core_size;	// 0xcd0
	float field_cd4;	// 0xcd4
	float field_cd8;	// 0xcd8
	float core_alpha;	// 0xcdc
	char unk_ce0[8];
	vec3_t hit_angles;	// 0xce8
	sprite_t particles[64];	// 0xcf4
	c_item_t *trail_shader;	// 0x17f4
	float trail_time;	// 0x17f8, until the next particle
	plasma_quad_t heat;	// 0x17fc
	vec3_t heat_position;	// 0x18d8
	float heat_size;	// 0x18e4
	float field_18e8;	// 0x18e8
	float field_18ec;	// 0x18ec
	float heat_alpha;	// 0x18f0
	char unk_18f4[8];
	bool decal_done;	// 0x18fc
	vec3_t hit_direction;	// 0x1900
	vec3_t hit_position;	// 0x190c
	plasma_finger_t fingers[3];	// 0x1918
	int finger_count;	// 0x27b8
	entity_t *hit_entities[1];	// 0x27bc
	int hit_count;	// 0x27c0
	snd_element_t *hit_sound;	// 0x27c4
	object_e *light;	// 0x27c8, the child called "light"
	bool heat_visible;	// 0x27cc
	int kill_pending;	// 0x27d0
	char unk_27d4[4];
	actor_proj_plasma_e();
	virtual ~actor_proj_plasma_e();
	virtual const char *get_classname() { return classname_actor_proj_plasma; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_131(const char *key, float value);
	virtual void vf_136();	// slot 136
	void sub_4d0a0(plasma_finger_t *f);
	void sub_4de20();
	void sub_4dfe0();	// grows the flash of the explosion
	void sub_4e110();	// grows the heat
	void sub_4e680();
	void sub_4e6b0();
	void sub_4e750(plasma_finger_t *f);
	void sub_4e8f0();
	void sub_4ead0();
	void sub_4eb30();
	void sub_4ebf0();
	void sub_4ecc0();
	void sub_4f050(int count);
};

#endif
