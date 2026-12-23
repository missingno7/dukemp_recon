// cmp_set: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CMP_SET_E_H
#define GAME_CMP_SET_E_H
#include "game/game.h"

extern const char *classname_cmp_set;

class cmp_set_e : public logic_e {	// size 0x1cc
public:
	dstring_t values;	// 0xe4
	bool pass_through;	// 0xe8
	int signal_type;	// 0xec
	int compare_type;	// 0xf0
	pin_t input;	// 0xf4
	pin_t output;	// 0x15c
	int count;	// 0x1c4, name ours
	int *set;	// 0x1c8: the numbers in values, name ours
	cmp_set_e();
	virtual ~cmp_set_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_signal_type; }
	virtual const char *get_classname() { return classname_cmp_set; }
	virtual const char *get_default_name() { return classname_cmp_set; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	bool sub_abf40();
	static evalue_def_t evd_compare_type, evd_values, evd_pass_through, evd_signal_type;
	static evalue_def_t *last_evalue_def() { return &evd_signal_type; }
};

#endif
