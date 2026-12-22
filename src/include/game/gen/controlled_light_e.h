// controlled_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CONTROLLED_LIGHT_E_H
#define GAME_CONTROLLED_LIGHT_E_H
#include "game/game.h"

class controlled_light_e : public light_e {	// size 0xb54
public:
	bool start_on;	// 0xa80
	pin_t activate;	// 0xa84
	pin_t power;	// 0xaec
	controlled_light_e();
	virtual ~controlled_light_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_on; }
	virtual const char *get_classname() { return "controlled_light"; }
	virtual const char *get_default_name() { return "light_ctl"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_start_on;
	static evalue_def_t *last_evalue_def() { return &evd_start_on; }
};

#endif
