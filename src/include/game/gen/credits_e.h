// credits: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CREDITS_E_H
#define GAME_CREDITS_E_H
#include "game/game.h"

extern const char *classname_credits;

class credits_e : public object_e {	// size 0xae8
public:
	float roll_rate;	// 0xa14
	pin_t execute;	// 0xa18
	pin_t finished;	// 0xa80
	credits_e();
	virtual ~credits_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_roll_rate; }
	virtual const char *get_classname() { return classname_credits; }
	virtual const char *get_default_name() { return classname_credits; }
	virtual void c_handler();
	virtual void destroy();
	void sub_ac590();	// the end of the credits
	static evalue_def_t evd_roll_rate;
	static evalue_def_t *last_evalue_def() { return &evd_roll_rate; }
};

#endif
