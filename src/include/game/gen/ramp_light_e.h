// ramp_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_RAMP_LIGHT_E_H
#define GAME_RAMP_LIGHT_E_H
#include "game/game.h"

class ramp_light_e : public light_e {	// size 0xb0c
public:
	float on_value;	// 0xa80
	float off_value;	// 0xa84
	float on_delay;	// 0xa88
	float off_delay;	// 0xa8c
	float rise_time;	// 0xa90
	float fall_time;	// 0xa94
	bool start_on;	// 0xa98
	pin_t activate;	// 0xa9c
	float field_b04;	// 0xb04
	int field_b08;	// 0xb08
	ramp_light_e();
	virtual ~ramp_light_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_on; }
	virtual const char *get_classname() { return "ramp_light"; }
	virtual const char *get_default_name() { return "light_rmp"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_on_value, evd_off_value, evd_on_delay, evd_off_delay, evd_rise_time, evd_fall_time, evd_start_on;
	static evalue_def_t *last_evalue_def() { return &evd_start_on; }
};

#endif
