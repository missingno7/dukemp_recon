// 1of4: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME__1OF4_E_H
#define GAME__1OF4_E_H
#include "game/game.h"

class _1of4_e : public logic_e {	// size 0x2f0
public:
	pin_t input;	// 0xe4
	pin_t output0;	// 0x14c
	pin_t output1;	// 0x1b4
	pin_t output2;	// 0x21c
	pin_t output3;	// 0x284
	int field_2ec;	// 0x2ec
	_1of4_e();
	virtual ~_1of4_e();
	virtual const char *get_classname() { return "1of4"; }
	virtual const char *get_default_name() { return "one_four"; }
	virtual void handler();
	virtual void system();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
};

#endif
