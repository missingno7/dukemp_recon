// actor_groundfire: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders,
// the other member names are ours too.
#ifndef GAME_ACTOR_GROUNDFIRE_E_H
#define GAME_ACTOR_GROUNDFIRE_E_H
#include "game/gen/actor_mover_e.h"
#include "game/game_types.h"

extern const char *classname_actor_groundfire;

// One flame or a piece of its trail. Name ours.
struct groundfire_flame_t {	// size 0x44
	vec3_t pos;	// 0x0
	vec3_t velocity;	// 0xc
	bool used;	// 0x18
	bool leader;	// 0x19: does damage and leaves a trail
	float life;	// 0x1c
	float size;	// 0x20
	float shrink;	// 0x24
	float alpha;	// 0x28
	float fade;	// 0x2c
	float fade_life;	// 0x30: fades when less life than this is left
	int field_34;	// 0x34
	int field_38;	// 0x38
	float trail_time;	// 0x3c: when the last piece of the trail was made
	float phase;	// 0x40
};

class actor_groundfire_e : public actor_mover_e {	// size 0x14dc
public:
	c_item_t *flame_shader;	// 0xb1c
	groundfire_flame_t flames[32];	// 0xb20
	int next_flame;	// 0x13a0
	vec3_t field_13a4;	// 0x13a4
	float gravity_scale;	// 0x13b0
	vec3_t field_13b4;	// 0x13b4
	vec3_t field_13c0;	// 0x13c0
	float time_step;	// 0x13cc
	float end_time;	// 0x13d0
	float damage;	// 0x13d4
	glow_sprite_t glow;	// 0x13d8
	bool touched;	// 0x14d8
	bool burning;	// 0x14d9: the flames have been lit
	actor_groundfire_e();
	virtual ~actor_groundfire_e();
	virtual const char *get_classname() { return classname_actor_groundfire; }
	virtual const char *get_default_name() { return classname_actor_groundfire; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void vf_131();	// slot 131
	void draw_glow();	// 0x6c360
	void update_flames();	// 0x6c610
	void add_trail(groundfire_flame_t *flame);	// 0x6c770
	void draw_flames(const vec3_t &camera);	// 0x6c990
	groundfire_flame_t *add_flame();	// 0x6ca90
	void burn(groundfire_flame_t *flame);	// 0x6cae0
};

#endif
