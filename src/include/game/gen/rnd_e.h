// rnd: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_RND_E_H
#define GAME_RND_E_H
#include "game/game.h"

class rnd_e : public logic_e {	// size 0x1c0
public:
	pin_t trigger;	// 0xe4
	pin_t output;	// 0x14c
	bool field_1b4;	// 0x1b4
	int min_range;	// 0x1b8
	int max_range;	// 0x1bc
	rnd_e();
	virtual ~rnd_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_max_range; }
	virtual const char *get_classname() { return "rnd"; }
	virtual const char *get_default_name() { return "rnd"; }
	virtual void handler();
	virtual void system();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_min_range, evd_max_range;
	static evalue_def_t *last_evalue_def() { return &evd_max_range; }
};

#endif
