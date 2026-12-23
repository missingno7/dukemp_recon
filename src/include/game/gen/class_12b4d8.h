// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12B4D8_H
#define GAME_CLASS_12B4D8_H
#include "game/gen/class_12bbc0.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;

class class_12b4d8 : public class_12bbc0 {	// size 0xf60
public:
	snd_element_t *field_ee0;	// 0xee0
	snd_element_t *field_ee4;	// 0xee4
	snd_element_t *field_ee8;	// 0xee8
	snd_element_t *field_eec;	// 0xeec
	snd_element_t *field_ef0;	// 0xef0
	snd_element_t *field_ef4;	// 0xef4
	float field_ef8;	// 0xef8
	float field_efc;	// 0xefc
	float field_f00;	// 0xf00
	float field_f04;	// 0xf04
	float field_f08;	// 0xf08
	float field_f0c;	// 0xf0c
	bool field_f10;	// 0xf10
	bool field_f11;	// 0xf11
	int field_f14;	// 0xf14
	bool field_f18;	// 0xf18
	char unk_f19[63];
	int field_f58;	// 0xf58
	int field_f5c;	// 0xf5c
	class_12b4d8();
	virtual ~class_12b4d8();
	virtual const char *get_default_name();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void vf_101(int type, float damage, const damage_source_t *source);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void vf_104(int a1);
	virtual void vf_152();
	virtual void vf_186();
	virtual void vf_188();
	virtual void vf_192(bool a1, bool a2, int a3, int a4);
	virtual void vf_199(int a1);
	virtual void vf_201(int a1);
	virtual const char *vf_204();
	virtual monst_anim_set_t *vf_206();
	void sub_2abd0(float a1);
	void sub_2ac10(int a1);
};

#endif
