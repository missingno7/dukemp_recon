// monst_fly: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_FLY_E_H
#define GAME_MONST_FLY_E_H
#include "game/gen/class_12c288.h"

extern const char *classname_monst_fly;

class monst_fly_e : public class_12c288 {	// size 0xf14
public:
	snd_element_t *field_ef0;	// 0xef0
	bool field_ef4;	// 0xef4
	float field_ef8;	// 0xef8
	int field_efc;	// 0xefc
	int field_f00;	// 0xf00
	int field_f04;	// 0xf04
	float field_f08;	// 0xf08
	int morph_target_level;	// 0xf0c
	c_item_t *field_f10;	// 0xf10
	monst_fly_e();
	virtual ~monst_fly_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_morph_target_level; }
	virtual const char *get_classname() { return classname_monst_fly; }
	virtual const char *get_default_name() { return classname_monst_fly; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void set_alpha(float a1);
	virtual bool vf_145();
	virtual void vf_149();
	virtual bool vf_164();
	virtual vec3_t vf_184(int a1);
	virtual void vf_190(const monst_alert_t *a1);
	virtual void vf_192(bool a1, bool a2, int a3, int a4);
	virtual void vf_194(bool a1);
	virtual void vf_197(const vec3_t &a1);
	virtual const char *vf_204();
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206();
	void sub_36ad0();
	static evalue_def_t evd_morph_target_level;
	static evalue_def_t *last_evalue_def() { return &evd_morph_target_level; }
};

#endif
