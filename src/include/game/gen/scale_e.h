// scale: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SCALE_E_H
#define GAME_SCALE_E_H
#include "game/game.h"

class scale_e : public logic_e {	// size 0x1c8
public:
	pin_t input;	// 0xe4
	pin_t output;	// 0x14c
	int input_min;	// 0x1b4
	int input_max;	// 0x1b8
	int output_min;	// 0x1bc
	int output_max;	// 0x1c0
	bool wrap_input;	// 0x1c4
	scale_e();
	virtual ~scale_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_wrap_input; }
	virtual const char *get_classname() { return "scale"; }
	virtual const char *get_default_name() { return "scale"; }
	virtual void handler();
	virtual void system();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_input_min, evd_output_min, evd_input_max, evd_output_max, evd_wrap_input;
	static evalue_def_t *last_evalue_def() { return &evd_wrap_input; }
};

#endif
