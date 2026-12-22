// flip-flop: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_FLIP_FLOP_E_H
#define GAME_FLIP_FLOP_E_H
#include "game/game.h"

class flip_flop_e : public logic_e {	// size 0x21c
public:
	pin_t input;	// 0xe4
	pin_t reset;	// 0x14c
	pin_t output;	// 0x1b4
	flip_flop_e();
	virtual ~flip_flop_e();
	virtual const char *get_classname() { return "flip-flop"; }
	virtual const char *get_default_name() { return "flipflop"; }
	virtual void handler();
	virtual void system();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
};

#endif
