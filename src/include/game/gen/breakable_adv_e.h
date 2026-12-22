// breakable_adv: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BREAKABLE_ADV_E_H
#define GAME_BREAKABLE_ADV_E_H
#include "game/gen/breakable_e.h"

extern const char *classname_breakable_adv;

class breakable_adv_e : public breakable_e {	// size 0xc8c
public:
	bool start_active;	// 0xbe0
	bool debris;	// 0xbe1
	int damage_type;	// 0xbe4
	bool boss_damage;	// 0xbe8
	pin_t active;	// 0xbec
	bool field_c54;	// 0xc54
	char unk_c55[43];
	dstring_t field_c80;	// 0xc80
	int field_c84;	// 0xc84
	bool field_c88;	// 0xc88
	breakable_adv_e();
	virtual ~breakable_adv_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_boss_damage; }
	virtual const char *get_classname() { return classname_breakable_adv; }
	virtual const char *get_default_name() { return classname_breakable_adv; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void damage(object_e *, float);
	virtual void vf_111();
	void sub_ba8c0();
	static evalue_def_t evd_start_active, evd_debris, evd_damage_type, evd_outside_lit, evd_boss_damage;
	static evalue_def_t *last_evalue_def() { return &evd_boss_damage; }
};

#endif
