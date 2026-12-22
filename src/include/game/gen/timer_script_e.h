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
	int field_1bc;	// 0x1bc
	int field_1c0;	// 0x1c0
	int field_1c4;	// 0x1c4
	float field_1c8;	// 0x1c8
	bool field_1cc;	// 0x1cc
	timer_script_e();
	virtual ~timer_script_e();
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
