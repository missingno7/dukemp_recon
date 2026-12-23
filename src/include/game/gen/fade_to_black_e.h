// fade_to_black: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_FADE_TO_BLACK_E_H
#define GAME_FADE_TO_BLACK_E_H
#include "game/game.h"

extern const char *classname_fade_to_black;

class fade_to_black_e : public object_e {	// size 0xaf0
public:
	float fadetime;	// 0xa14
	float field_a18;	// 0xa18
	int fadetype;	// 0xa1c
	pin_t trigger;	// 0xa20
	pin_t finished;	// 0xa88
	fade_to_black_e();
	virtual ~fade_to_black_e();
	virtual const char *get_classname() { return classname_fade_to_black; }
	virtual const char *get_default_name() { return classname_fade_to_black; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual evalue_def_t *get_evalue_root() { return &evd_fadetype; }
	static evalue_def_t evd_fadetime, evd_fadetype;
	static evalue_def_t *last_evalue_def() { return &evd_fadetype; }
};

#endif
