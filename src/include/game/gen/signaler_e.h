// signaler: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SIGNALER_E_H
#define GAME_SIGNALER_E_H
#include "game/game.h"

extern const char *classname_signaler;

class signaler_e : public logic_e {	// size 0x1b8
public:
	int signal_val;	// 0xe4
	pin_t activate;	// 0xe8
	pin_t signal;	// 0x150
	signaler_e();
	virtual ~signaler_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_signal_val; }
	virtual const char *get_classname() { return classname_signaler; }
	virtual const char *get_default_name() { return classname_signaler; }
	virtual void handler();
	static evalue_def_t evd_signal_val;
	static evalue_def_t *last_evalue_def() { return &evd_signal_val; }
};

#endif
