// gen_sprite: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_GEN_SPRITE_E_H
#define GAME_GEN_SPRITE_E_H
#include "game/game.h"

class gen_sprite_e : public object_e {	// size 0xb00
public:
	char shader[64];	// 0xa14
	int x_size;	// 0xa54
	int y_size;	// 0xa58
	float x_tile;	// 0xa5c
	float y_tile;	// 0xa60
	int sprite_type;	// 0xa64
	c_item_t *field_a68;	// 0xa68
	vec3_t corners[4];	// 0xa6c
	vec2_t uvs[4];	// 0xa9c
	unsigned long colors[4];	// 0xabc
	vec3_t corners2[4];	// 0xacc, the second quad of sprite_type 4
	float radius;	// 0xafc
	gen_sprite_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_sprite_type; }
	virtual const char *get_classname() { return "gen_sprite"; }
	virtual const char *get_default_name() { return "sprite"; }
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	static evalue_def_t evd_position, evd_shader, evd_x_size, evd_y_size, evd_x_tile, evd_y_tile, evd_sprite_type;
	static evalue_def_t *last_evalue_def() { return &evd_sprite_type; }
};

#endif
