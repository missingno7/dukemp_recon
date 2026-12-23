// mover_elect: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MOVER_ELECT_E_H
#define GAME_MOVER_ELECT_E_H
#include "game/gen/mover_adv_e.h"

extern const char *classname_mover_elect;

class boss_mechnukem_head_e;
class electric_effect_t;

class mover_elect_e : public mover_adv_e {	// size 0x1010
public:
	int damage_per_diff;	// 0xf94
	bool mechnukem;	// 0xf98
	pin_t electrified;	// 0xf9c
	boss_mechnukem_head_e *field_1004;	// 0x1004
	electric_effect_t *effect;	// 0x1008
	snd_element_t *sound;	// 0x100c
	mover_elect_e();
	virtual ~mover_elect_e();
	virtual const char *get_classname() { return classname_mover_elect; }
	virtual const char *get_default_name() { return classname_mover_elect; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual evalue_def_t *get_evalue_root() { return &evd_damage_per_diff; }
	static evalue_def_t evd_mechnukem, evd_outside_lit, evd_damage_per_diff;
	static evalue_def_t *last_evalue_def() { return &evd_damage_per_diff; }
};

#endif
