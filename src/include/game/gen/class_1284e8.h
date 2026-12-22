// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_1284E8_H
#define GAME_CLASS_1284E8_H
#include "game/gen/class_12bbc0.h"

class class_1284e8 : public class_12bbc0 {	// size 0x1000
public:
	char unk_ed8[8];
	int field_ee0;	// 0xee0
	float field_ee4;	// 0xee4
	float field_ee8;	// 0xee8
	float field_eec;	// 0xeec
	float field_ef0;	// 0xef0
	int field_ef4;	// 0xef4
	float field_ef8;	// 0xef8
	int field_efc;	// 0xefc
	int field_f00;	// 0xf00
	int field_f04;	// 0xf04
	int field_f08;	// 0xf08
	int field_f0c;	// 0xf0c
	int field_f10;	// 0xf10
	int field_f14;	// 0xf14
	int field_f18;	// 0xf18
	int field_f1c;	// 0xf1c
	int field_f20;	// 0xf20
	int field_f24;	// 0xf24
	int field_f28;	// 0xf28
	snd_element_t *field_f2c;	// 0xf2c
	char unk_f30[4];
	snd_element_t *field_f34;	// 0xf34
	snd_element_t *field_f38;	// 0xf38
	c_item_t *field_f3c;	// 0xf3c
	char unk_f40[120];
	int field_fb8;	// 0xfb8
	int field_fbc;	// 0xfbc
	int field_fc0;	// 0xfc0
	int field_fc4;	// 0xfc4
	int field_fc8;	// 0xfc8
	int field_fcc;	// 0xfcc
	bool field_fd0;	// 0xfd0
	float field_fd4;	// 0xfd4
	float field_fd8;	// 0xfd8
	float field_fdc;	// 0xfdc
	float field_fe0;	// 0xfe0
	float field_fe4;	// 0xfe4
	float field_fe8;	// 0xfe8
	float field_fec;	// 0xfec
	float field_ff0;	// 0xff0
	int field_ff4;	// 0xff4
	int field_ff8;	// 0xff8
	int field_ffc;	// 0xffc
	class_1284e8();
	virtual ~class_1284e8();
	virtual const char *get_default_name();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void vf_149();
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_153();
	virtual bool vf_164();
	virtual void vf_165();
	virtual void vf_166();
	virtual void vf_186();
	virtual void vf_187();
	virtual void vf_191(int a1, float a2, int a3, int a4, int a5);
	virtual void vf_192(int a1, int a2, int a3, int a4);
	virtual void vf_199(int a1);
	virtual void vf_201(int a1);
	virtual int vf_204();
	virtual void vf_205();
	virtual void vf_206();
	virtual void vf_207(int a1, int a2);
	virtual void vf_214();	// slot 214
	virtual void vf_215();	// slot 215
	void sub_1c7c0();
	bool sub_1d2e0();
	void sub_1d460();
	void sub_1e560();
	void sub_1e5e0();
};

#endif
