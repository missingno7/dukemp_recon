// explo_effect1: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_EXPLO_EFFECT1_E_H
#define GAME_EXPLO_EFFECT1_E_H
#include "game/game.h"

extern const char *classname_explo_effect1;

// Names ours.
struct effect_particle_t {	// size 0x84
	vec3_t position;	// 0x0
	int field_c;	// 0xc
	float size;	// 0x10
	char unk_14[24];
	int type;	// 0x2c
	vec3_t velocity;	// 0x30
	float life;	// 0x3c
	float field_40;	// 0x40
	bool field_44;	// 0x44
	int field_48;	// 0x48
	float alpha;	// 0x4c
	float fade;	// 0x50
	float field_54;	// 0x54
	float field_58;	// 0x58
	char unk_5c[28];
	int field_78;	// 0x78
	char unk_7c[4];
	effect_particle_t *next;	// 0x80
};

class explo_effect1_e : public object_e {	// size 0x2550
public:
	char unk_a14[4];
	bool field_a18;	// 0xa18
	char unk_a19[23];
	float field_a30;	// 0xa30
	char unk_a34[120];
	vec3_t vertices[6];	// 0xaac
	vec2_t texcoords[6];	// 0xaf4
	unsigned long colors[6];	// 0xb24
	c_item_t *field_b3c;	// 0xb3c
	char unk_b40[12];
	float field_b4c;	// 0xb4c
	float field_b50;	// 0xb50
	float field_b54;	// 0xb54
	float field_b58;	// 0xb58
	float field_b5c;	// 0xb5c
	int field_b60;	// 0xb60
	char unk_b64[12];
	float field_b70;	// 0xb70
	bool field_b74;	// 0xb74
	char unk_b75[6499];
	bool sparks_up;	// 0x24d8
	char unk_24d9[11];
	float sparks_min_life;	// 0x24e4
	float sparks_max_life;	// 0x24e8
	float sparks_size;	// 0x24ec
	int sparks_count;	// 0x24f0
	float sparks_radius;	// 0x24f4
	float sparks_min_speed;	// 0x24f8
	float sparks_max_speed;	// 0x24fc
	int sparks_field_2500;	// 0x2500
	char unk_2504[76];
	explo_effect1_e();
	virtual ~explo_effect1_e();
	virtual const char *get_classname() { return classname_explo_effect1; }
	virtual const char *get_default_name() { return "Selectable_Debris"; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	void sub_cfb80();
	void sub_d0270(vec3_t *a1, vec3_t *a2, float a3);
	void sub_d0470(vec3_t *a1, vec3_t *a2, float a3, float a4);
	effect_particle_t *sub_d1430(int a1);
	void sub_d0620();
	void sub_d08b0();
	void sub_d0e80();
	void sub_d1550();
};

#endif
