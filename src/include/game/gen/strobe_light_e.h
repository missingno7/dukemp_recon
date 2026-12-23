// strobe_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_STROBE_LIGHT_E_H
#define GAME_STROBE_LIGHT_E_H
#include "game/game.h"

class strobe_light_e : public light_e {	// size 0xb04
public:
	float on_value;	// 0xa80
	float off_value;	// 0xa84
	float frequency;	// 0xa88
	float field_a8c;	// 0xa8c, time in the current phase
	bool field_a90;	// 0xa90
	char unk_a91[3];
	float period;	// 0xa94, 1 / frequency
	bool start_on;	// 0xa98
	pin_t activate;	// 0xa9c
	strobe_light_e();
	virtual ~strobe_light_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_on; }
	virtual const char *get_classname() { return "strobe_light"; }
	virtual const char *get_default_name() { return "light_strb"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_on_value, evd_off_value, evd_frequency, evd_start_on;
	static evalue_def_t *last_evalue_def() { return &evd_start_on; }
};

#endif
