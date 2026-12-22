// nand_3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_NAND_3_E_H
#define GAME_NAND_3_E_H
#include "game/game.h"

class nand_3_e : public logic_e {	// size 0x284
public:
	pin_t input1;	// 0xe4
	pin_t input2;	// 0x14c
	pin_t input3;	// 0x1b4
	pin_t output;	// 0x21c
	nand_3_e();
	virtual ~nand_3_e();
	virtual const char *get_classname() { return "nand_3"; }
	virtual const char *get_default_name() { return "nand_three"; }
	virtual void handler();
	virtual void system();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
};

#endif
