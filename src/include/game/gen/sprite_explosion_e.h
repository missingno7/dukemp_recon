// sprite_explosion: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SPRITE_EXPLOSION_E_H
#define GAME_SPRITE_EXPLOSION_E_H
#include "game/game.h"

extern const char *classname_sprite_explosion;

class sprite_explosion_e : public object_e {	// size 0x1450
public:
	char unk_a14[4];
	float field_a18;	// 0xa18
	float field_a1c;	// 0xa1c
	float field_a20;	// 0xa20
	char unk_a24[2600];
	c_item_t *field_144c;	// 0x144c
	sprite_explosion_e();
	virtual ~sprite_explosion_e();
	virtual const char *get_classname() { return classname_sprite_explosion; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
};

#endif
