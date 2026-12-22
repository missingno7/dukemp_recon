// timer: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_TIMER_E_H
#define GAME_TIMER_E_H
#include "game/game.h"

class timer_e : public logic_e {	// size 0x22c
public:
	pin_t active;	// 0xe4
	pin_t signal;	// 0x14c
	pin_t curr_time;	// 0x1b4
	float field_21c;	// 0x21c
	bool start_running;	// 0x220
	float period;	// 0x224
	bool trigger_once;	// 0x228
	timer_e();
	virtual ~timer_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_trigger_once; }
	virtual const char *get_classname() { return "timer"; }
	virtual const char *get_default_name() { return "timer"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_start_running, evd_period, evd_trigger_once;
	static evalue_def_t *last_evalue_def() { return &evd_trigger_once; }
};

#endif
