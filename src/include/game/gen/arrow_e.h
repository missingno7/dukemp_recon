// arrow: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ARROW_E_H
#define GAME_ARROW_E_H
#include "game/game.h"

extern const char *classname_arrow;

class arrow_e : public object_e {	// size 0xa60
public:
	int field_a14;	// 0xa14
	int field_a18;	// 0xa18
	int field_a1c;	// 0xa1c
	int field_a20;	// 0xa20
	float field_a24;	// 0xa24
	int field_a28;	// 0xa28
	int field_a2c;	// 0xa2c
	int field_a30;	// 0xa30
	float field_a34;	// 0xa34
	float field_a38;	// 0xa38
	char unk_a3c[4];
	c_item_t *field_a40;	// 0xa40
	c_item_t *field_a44;	// 0xa44
	int field_a48;	// 0xa48
	char unk_a4c[20];
	arrow_e();
	virtual ~arrow_e();
	virtual const char *get_classname() { return classname_arrow; }
	virtual const char *get_default_name() { return classname_arrow; }
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
};

#endif
