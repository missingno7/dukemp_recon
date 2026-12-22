// and_4: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AND_4_E_H
#define GAME_AND_4_E_H
#include "game/game.h"

class and_4_e : public logic_e {	// size 0x2f0
public:
	int signal_type;	// 0xe4
	pin_t input1;	// 0xe8
	pin_t input2;	// 0x150
	pin_t input3;	// 0x1b8
	pin_t input4;	// 0x220
	pin_t output;	// 0x288
	and_4_e();
	virtual ~and_4_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_signal_type; }
	virtual const char *get_classname() { return "and_4"; }
	virtual const char *get_default_name() { return "and_four"; }
	virtual void handler();
	virtual void system();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_signal_type;
	static evalue_def_t *last_evalue_def() { return &evd_signal_type; }
};

#endif
