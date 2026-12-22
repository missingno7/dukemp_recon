// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_137378_H
#define GAME_CLASS_137378_H
#include "game/gen/actor_mover_e.h"

class class_137378 : public actor_mover_e {	// size 0xb74
public:
	bool field_b1c;	// 0xb1c
	bool field_b1d;	// 0xb1d
	int field_b20;	// 0xb20
	int field_b24;	// 0xb24
	int field_b28;	// 0xb28
	int field_b2c;	// 0xb2c
	int field_b30;	// 0xb30
	int field_b34;	// 0xb34
	float field_b38;	// 0xb38
	float field_b3c;	// 0xb3c
	float field_b40;	// 0xb40
	float field_b44;	// 0xb44
	float field_b48;	// 0xb48
	float field_b4c;	// 0xb4c
	char unk_b50[8];
	int field_b58;	// 0xb58
	int field_b5c;	// 0xb5c
	float field_b60;	// 0xb60
	char unk_b64[4];
	int field_b68;	// 0xb68
	int field_b6c;	// 0xb6c
	bool field_b70;	// 0xb70
	bool field_b71;	// 0xb71
	class_137378();
	virtual ~class_137378();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void clip_delta(vec3_t *);
	virtual void touch(colldesc_t *);
	virtual void vf_95();
	virtual void vf_96();
	virtual void vf_99(int a1);
	virtual void vf_130();
	virtual void vf_131();	// slot 131
	virtual void vf_132();	// slot 132
	virtual void vf_133();	// slot 133
	virtual void vf_134(int a1, int a2);	// slot 134
	virtual void vf_135(const vec3_t &a1);	// slot 135
	virtual void vf_136(int a1);	// slot 136
	virtual int vf_137(int a1, int a2);	// slot 137
	virtual int vf_138(int a1);	// slot 138
	virtual int vf_139();	// slot 139
	virtual void vf_140();	// slot 140
	virtual void vf_141();	// slot 141
	virtual void vf_142();	// slot 142
	void sub_8d8c0();
};

#endif
