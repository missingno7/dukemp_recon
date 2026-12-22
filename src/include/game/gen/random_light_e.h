// random_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_RANDOM_LIGHT_E_H
#define GAME_RANDOM_LIGHT_E_H
#include "game/game.h"

class random_light_e : public light_e {	// size 0xb0c
public:
	float on_value;	// 0xa80
	float off_value;	// 0xa84
	float on_delay_min;	// 0xa88
	float on_delay_max;	// 0xa8c
	float off_delay_min;	// 0xa90
	float off_delay_max;	// 0xa94
	bool start_on;	// 0xa98
	float field_a9c;	// 0xa9c
	bool field_aa0;	// 0xaa0
	pin_t activate;	// 0xaa4
	random_light_e();
	virtual ~random_light_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_on; }
	virtual const char *get_classname() { return "random_light"; }
	virtual const char *get_default_name() { return "light_rnd"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_on_value, evd_off_value, evd_off_delay_min, evd_off_delay_max, evd_on_delay_min, evd_on_delay_max, evd_start_on;
	static evalue_def_t *last_evalue_def() { return &evd_start_on; }
};

#endif
