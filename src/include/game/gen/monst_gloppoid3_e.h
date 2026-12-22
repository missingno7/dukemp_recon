// monst_gloppoid3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_GLOPPOID3_E_H
#define GAME_MONST_GLOPPOID3_E_H
#include "game/gen/class_128f48.h"

extern const char *classname_monst_gloppoid3;

class monst_gloppoid3_e : public class_128f48 {	// size 0xf2c
public:
	bool field_f14;	// 0xf14
	bool field_f15;	// 0xf15
	bool field_f16;	// 0xf16
	int field_f18;	// 0xf18
	char unk_f1c[4];
	float field_f20;	// 0xf20
	float field_f24;	// 0xf24
	float field_f28;	// 0xf28
	virtual const char *get_classname() { return classname_monst_gloppoid3; }
	virtual const char *get_default_name() { return classname_monst_gloppoid3; }
	virtual void c_handler();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_205();
};

#endif
