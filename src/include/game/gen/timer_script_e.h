// timer_script: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_TIMER_SCRIPT_E_H
#define GAME_TIMER_SCRIPT_E_H
#include "game/game.h"

extern const char *classname_timer_script;

class timer_script_e : public logic_e {	// size 0x1d0
public:
	dstring_t script;	// 0xe4
	bool start_on;	// 0xe8
	bool start_active;	// 0xe9
	bool run_once;	// 0xea
	pin_t active;	// 0xec
	pin_t signal;	// 0x154
	float *delays;	// 0x1bc: numbers of the script, name ours
	int delay_count;	// 0x1c0, name ours
	int delay_index;	// 0x1c4, name ours
	float elapsed;	// 0x1c8, name ours
	bool on;	// 0x1cc, name ours
	timer_script_e();
	virtual ~timer_script_e();
	void sub_b72b0();	// reads the script
	virtual evalue_def_t *get_evalue_root() { return &evd_run_once; }
	virtual const char *get_classname() { return classname_timer_script; }
	virtual const char *get_default_name() { return classname_timer_script; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	static evalue_def_t evd_script, evd_start_active, evd_start_on, evd_run_once;
	static evalue_def_t *last_evalue_def() { return &evd_run_once; }
};

#endif
