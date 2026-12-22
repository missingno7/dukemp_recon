// sprite: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SPRITE_E_H
#define GAME_SPRITE_E_H
#include "game/game.h"

class sprite_e : public object_e {	// size 0xa60
public:
	char shader[64];	// 0xa14
	float x_scale;	// 0xa54
	float y_scale;	// 0xa58
	c_item_t *field_a5c;	// 0xa5c
	sprite_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_y_scale; }
	virtual const char *get_classname() { return "sprite"; }
	virtual const char *get_default_name() { return "sprite"; }
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	static evalue_def_t evd_position, evd_shader, evd_x_scale, evd_y_scale;
	static evalue_def_t *last_evalue_def() { return &evd_y_scale; }
};

#endif
