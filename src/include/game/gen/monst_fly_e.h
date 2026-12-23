// monst_fly: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_FLY_E_H
#define GAME_MONST_FLY_E_H
#include "game/gen/class_12c288.h"

extern const char *classname_monst_fly;

class monst_fly_e : public class_12c288 {	// size 0xf14
public:
	snd_element_t *sound;	// 0xef0
	bool alarmed;	// 0xef4, flies around alert_position
	float alarm_time;	// 0xef8, end of the alarm; later the time of death
	vec3_t alert_position;	// 0xefc
	float brightness;	// 0xf08, 0..255
	int morph_target_level;	// 0xf0c
	c_item_t *shader;	// 0xf10
	static monst_anim_set_t anims;	// 0x17f798
	monst_fly_e();
	virtual ~monst_fly_e();
	virtual const char *get_classname() { return classname_monst_fly; }
	virtual const char *get_default_name() { return classname_monst_fly; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void set_alpha(float alpha);
	virtual bool vf_145();
	virtual void vf_149();
	virtual bool vf_164();
	virtual vec3_t vf_184(int index);
	virtual void vf_190(const monst_alert_t *alert);
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual void vf_194(bool gib);
	virtual void vf_197(const vec3_t &a1) {}
	virtual const char *vf_204() { return "fly_anims"; }
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206() { return &anims; }
	void draw_sprite();	// 0x36ad0
	virtual evalue_def_t *get_evalue_root() { return &evd_morph_target_level; }
	static evalue_def_t evd_morph_target_level;
	static evalue_def_t *last_evalue_def() { return &evd_morph_target_level; }
};

#endif
