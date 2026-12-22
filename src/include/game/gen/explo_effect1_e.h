// explo_effect1: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_EXPLO_EFFECT1_E_H
#define GAME_EXPLO_EFFECT1_E_H
#include "game/game.h"

extern const char *classname_explo_effect1;

class explo_effect1_e : public object_e {	// size 0x2550
public:
	char unk_a14[4];
	bool field_a18;	// 0xa18
	char unk_a19[23];
	float field_a30;	// 0xa30
	char unk_a34[284];
	float field_b50;	// 0xb50
	float field_b54;	// 0xb54
	float field_b58;	// 0xb58
	float field_b5c;	// 0xb5c
	char unk_b60[16];
	float field_b70;	// 0xb70
	bool field_b74;	// 0xb74
	char unk_b75[6619];
	explo_effect1_e();
	virtual ~explo_effect1_e();
	virtual const char *get_classname() { return classname_explo_effect1; }
	virtual const char *get_default_name() { return "Selectable_Debris"; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	void sub_d0620();
	void sub_d08b0();
	void sub_d0e80();
	void sub_d1550();
};

#endif
