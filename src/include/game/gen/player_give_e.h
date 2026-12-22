// player_give: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PLAYER_GIVE_E_H
#define GAME_PLAYER_GIVE_E_H
#include "game/game.h"

extern const char *classname_player_give;

class player_give_e : public object_e {	// size 0xafc
public:
	int statistic;	// 0xa14
	int index;	// 0xa18
	int amount_easy;	// 0xa1c
	int amount_normal;	// 0xa20
	int amount_hard;	// 0xa24
	int max_triggers;	// 0xa28
	pin_t trigger;	// 0xa2c
	pin_t triggers_left;	// 0xa94
	player_give_e();
	virtual ~player_give_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_max_triggers; }
	virtual const char *get_classname() { return classname_player_give; }
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual const char *get_default_name() { return classname_player_give; }
	virtual void c_handler();
	static evalue_def_t evd_statistic, evd_index, evd_amount_easy, evd_amount_normal, evd_amount_hard, evd_max_triggers;
	static evalue_def_t *last_evalue_def() { return &evd_max_triggers; }
};

#endif
