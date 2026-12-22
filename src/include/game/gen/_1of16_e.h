// 1of16: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME__1OF16_E_H
#define GAME__1OF16_E_H
#include "game/game.h"

class _1of16_e : public logic_e {	// size 0x7d0
public:
	pin_t input;	// 0xe4
	pin_t output0;	// 0x14c
	pin_t output1;	// 0x1b4
	pin_t output2;	// 0x21c
	pin_t output3;	// 0x284
	pin_t output4;	// 0x2ec
	pin_t output5;	// 0x354
	pin_t output6;	// 0x3bc
	pin_t output7;	// 0x424
	pin_t output8;	// 0x48c
	pin_t output9;	// 0x4f4
	pin_t output10;	// 0x55c
	pin_t output11;	// 0x5c4
	pin_t output12;	// 0x62c
	pin_t output13;	// 0x694
	pin_t output14;	// 0x6fc
	pin_t output15;	// 0x764
	int field_7cc;	// 0x7cc
	_1of16_e();
	virtual ~_1of16_e();
	virtual const char *get_classname() { return "1of16"; }
	virtual const char *get_default_name() { return "one_sixteen"; }
	virtual void handler();
	virtual void system();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
};

#endif
