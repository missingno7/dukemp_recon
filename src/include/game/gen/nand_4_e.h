// nand_4: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_NAND_4_E_H
#define GAME_NAND_4_E_H
#include "game/game.h"

class nand_4_e : public logic_e {	// size 0x2ec
public:
	pin_t input1;	// 0xe4
	pin_t input2;	// 0x14c
	pin_t input3;	// 0x1b4
	pin_t field_21c;	// 0x21c
	pin_t output;	// 0x284
	nand_4_e();
	virtual ~nand_4_e();
	virtual const char *get_classname() { return "nand_4"; }
	virtual const char *get_default_name() { return "nand_four"; }
	virtual void handler();
	virtual void system();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
};

#endif
