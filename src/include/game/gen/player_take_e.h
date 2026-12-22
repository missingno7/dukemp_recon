// player_take: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PLAYER_TAKE_E_H
#define GAME_PLAYER_TAKE_E_H
#include "game/game.h"

extern const char *classname_player_take;

class player_take_e : public object_e {	// size 0xae8
public:
	int take;	// 0xa14
	pin_t trigger;	// 0xa18
	pin_t triggered;	// 0xa80
	player_take_e();
	virtual ~player_take_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_take; }
	virtual const char *get_classname() { return classname_player_take; }
	virtual const char *get_default_name() { return classname_player_take; }
	virtual void c_handler();
	static evalue_def_t evd_take;
	static evalue_def_t *last_evalue_def() { return &evd_take; }
};

#endif
