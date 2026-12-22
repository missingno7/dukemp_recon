// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_128F48_H
#define GAME_CLASS_128F48_H
#include "game/gen/class_12c288.h"
#include "game/gen/particles_e.h"

extern const char *classname_monst_gloppoid1;
extern const char *classname_monst_gloppoid2;

class class_128f48 : public class_12c288 {	// size 0xf14
public:
	float field_ef0;	// 0xef0
	float field_ef4;	// 0xef4
	float field_ef8;	// 0xef8
	float field_efc;	// 0xefc
	bool field_f00;	// 0xf00
	bool field_f01;	// 0xf01
	bool field_f02;	// 0xf02
	bool field_f03;	// 0xf03
	bool field_f04;	// 0xf04
	snd_element_t *field_f08;	// 0xf08
	snd_element_t *field_f0c;	// 0xf0c
	particles_e *field_f10;	// 0xf10
	class_128f48();
	virtual ~class_128f48();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void vf_107(double a1, unsigned char a2);
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_153();
	virtual void vf_154();
	virtual bool vf_157();
	virtual bool vf_158(const vec3_t &a1);
	virtual void vf_166();
	virtual void vf_170();
	virtual void vf_186();
	virtual void vf_192(bool a1, bool a2, int a3, int a4);
	virtual void vf_199(int a1);
	virtual void vf_201(int a1);
	virtual const char *vf_204();
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206();
	void sub_20130();
	void sub_20630();
	void sub_206b0();
};

#endif
