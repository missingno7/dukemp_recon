// sprite_explosion: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SPRITE_EXPLOSION_E_H
#define GAME_SPRITE_EXPLOSION_E_H
#include "game/game.h"

extern const char *classname_sprite_explosion;

// One of the ten puffs of smoke. Begins like glow_sprite_t of game_types.h, whose unknown members are probably the same.
// Kept here: more members in game_types.h change the stack slots of actor_gibs_e::init_chunks (0x6a6e0).
struct explosion_puff_t {	// size 0x104
	vec3_t corners[6];	// 0x0
	vec3_t vertices[6];	// 0x48
	vec2_t texcoords[6];	// 0x90
	unsigned long colors[6];	// 0xc0
	c_item_t *shader;	// 0xd8
	vec3_t pos;	// 0xdc, from the origin of the entity
	float size;	// 0xe8
	float rise;	// 0xec, units per second
	float life;	// 0xf0, seconds left
	float alpha;	// 0xf4
	float fade;	// 0xf8, alpha per second
	float fade_time;	// 0xfc, seconds before the end
	float time;	// 0x100
};

class sprite_explosion_e : public object_e {	// size 0x1450
public:
	float start_time;	// 0xa14
	float end_time;	// 0xa18
	float elapsed;	// 0xa1c
	float last_time;	// 0xa20
	explosion_puff_t puffs[10];	// 0xa24
	c_item_t *shader;	// 0x144c
	sprite_explosion_e();
	virtual ~sprite_explosion_e();
	virtual const char *get_classname() { return classname_sprite_explosion; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
};

#endif
