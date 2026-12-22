// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_130C50_H
#define GAME_CLASS_130C50_H
#include "game/gen/actor_model_e.h"

class class_130c50 : public actor_model_e {	// size 0xb90
public:
	int field_b00;	// 0xb00: index of the weapon
	int field_b04;	// 0xb04
	int field_b08;	// 0xb08
	int field_b0c;	// 0xb0c
	int field_b10;	// 0xb10
	float field_b14;	// 0xb14
	float field_b18;	// 0xb18
	float field_b1c;	// 0xb1c
	int field_b20;	// 0xb20
	skmod_anim_t *field_b24;	// 0xb24
	bool field_b28;	// 0xb28
	float field_b2c;	// 0xb2c
	int field_b30;	// 0xb30
	bool field_b34;	// 0xb34
	char unk_b35[3];
	bool field_b38;	// 0xb38
	float field_b3c;	// 0xb3c
	float field_b40;	// 0xb40
	bool field_b44;	// 0xb44
	char unk_b45[59];
	int field_b80;	// 0xb80
	bool field_b84;	// 0xb84
	bool field_b85;	// 0xb85
	char unk_b86[1];
	bool field_b87;	// 0xb87
	bool field_b88;	// 0xb88
	bool field_b89;	// 0xb89
	bool field_b8a;	// 0xb8a
	bool field_b8b;	// 0xb8b
	bool field_b8c;	// 0xb8c
	class_130c50();
	virtual ~class_130c50();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_128();	// slot 128
	virtual void vf_129();	// slot 129
	virtual void vf_130();	// slot 130
	virtual void vf_131(int a1);	// slot 131
	virtual void vf_132(int a1);	// slot 132
	virtual void vf_133(int a1, int a2);	// slot 133
	virtual void vf_134(int a1, int a2);	// slot 134
	virtual bool vf_135(int a1, int a2, int a3, int a4, int a5, int a6);	// slot 135
	virtual float vf_136();	// slot 136
	virtual void vf_137();	// slot 137
	virtual void vf_138();	// slot 138
	virtual void vf_139(int a1, bool a2);	// slot 139
	virtual void vf_140(const char *a1, int a2);	// slot 140
	virtual void vf_141(int a1);	// slot 141
	virtual int vf_142();	// slot 142
	virtual void vf_143(int a1);	// slot 143
	virtual void vf_144(int a1, int a2);	// slot 144
	void sub_50fc0(float a1);
	void sub_51520();
	void sub_51730();
	void sub_550a0();
	void sub_587f0();
	void sub_66030(const char *a1, int a2);
};

#endif
