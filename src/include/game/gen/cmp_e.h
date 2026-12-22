// cmp: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CMP_E_H
#define GAME_CMP_E_H
#include "game/game.h"

class cmp_e : public logic_e {	// size 0x22c
public:
	int compare_type;	// 0xe4
	int signal_type;	// 0xe8
	int default_A;	// 0xec
	int default_B;	// 0xf0
	pin_t input_A;	// 0xf4
	pin_t input_B;	// 0x15c
	pin_t output;	// 0x1c4
	cmp_e();
	virtual ~cmp_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_default_B; }
	virtual const char *get_classname() { return "cmp"; }
	virtual const char *get_default_name() { return "cmp"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_compare_type, evd_signal_type, evd_default_A, evd_default_B;
	static evalue_def_t *last_evalue_def() { return &evd_default_B; }
};

#endif
