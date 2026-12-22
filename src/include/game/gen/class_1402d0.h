// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_1402D0_H
#define GAME_CLASS_1402D0_H
#include "game/game.h"

class class_1402d0 : public entity_t {	// size 0x168
public:
	bool start_active;	// 0xe4
	pin_t active;	// 0xe8
	float field_150;	// 0x150
	float field_154;	// 0x154
	float field_158;	// 0x158
	float field_15c;	// 0x15c
	float field_160;	// 0x160
	float field_164;	// 0x164
	class_1402d0();
	virtual ~class_1402d0();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_active; }
	virtual void init();
	virtual void vf_64();	// slot 64
	virtual void vf_65();	// slot 65
	static evalue_def_t evd_start_active;
	static evalue_def_t *last_evalue_def() { return &evd_start_active; }
};

#endif
