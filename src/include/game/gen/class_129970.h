// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_129970_H
#define GAME_CLASS_129970_H
#include "game/gen/class_12c288.h"
#include "game/gen/free_light_e.h"
#include "game/gen/lens_flare_e.h"
#include "game/gen/particles_e.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;

class class_129970 : public class_12c288 {	// size 0xf54
public:
	char unk_ef0[4];
	snd_element_t *field_ef4;	// 0xef4
	snd_element_t *field_ef8;	// 0xef8
	snd_element_t *field_efc;	// 0xefc
	float field_f00;	// 0xf00
	float field_f04;	// 0xf04
	float field_f08;	// 0xf08
	free_light_e *field_f0c;	// 0xf0c
	int field_f10;	// 0xf10
	int field_f14;	// 0xf14
	int field_f18;	// 0xf18
	char unk_f1c[12];
	int field_f28;	// 0xf28
	int field_f2c;	// 0xf2c
	int field_f30;	// 0xf30
	int field_f34;	// 0xf34
	float field_f38;	// 0xf38
	int field_f3c;	// 0xf3c
	particles_e *field_f40;	// 0xf40
	int field_f44;	// 0xf44
	lens_flare_e *field_f48;	// 0xf48
	short field_f4c;	// 0xf4c
	bool field_f4e;	// 0xf4e
	bool field_f4f;	// 0xf4f
	bool field_f50;	// 0xf50
	bool field_f51;	// 0xf51
	class_129970();
	virtual ~class_129970();
	virtual const char *get_default_name();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void vf_106(unsigned char a1);
	virtual void vf_107(double a1, unsigned char a2);
	virtual void vf_147();
	virtual void vf_149();
	virtual void vf_150();
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_154();
	virtual void vf_192(bool a1, bool a2, int a3, int a4);
	virtual const char *vf_204();
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206();
	void sub_223c0();
	void sub_226d0(int a1);
	void sub_22850();
	void sub_22b80();
};

#endif
