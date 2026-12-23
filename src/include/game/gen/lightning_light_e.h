// lightning_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_LIGHTNING_LIGHT_E_H
#define GAME_LIGHTNING_LIGHT_E_H
#include "game/game.h"

class lightning_light_e : public light_e {	// size 0xb94
public:
	float on_value;	// 0xa80
	float off_value;	// 0xa84
	int flashes_min;	// 0xa88
	int flashes_max;	// 0xa8c
	float flash_length;	// 0xa90
	float periode_min;	// 0xa94
	float periode_max;	// 0xa98
	float delay_min;	// 0xa9c
	float delay_max;	// 0xaa0
	bool start_on;	// 0xaa4
	pin_t activate;	// 0xaa8
	pin_t flashing;	// 0xb10
	float field_b78;	// 0xb78
	float field_b7c;	// 0xb7c
	float field_b80;	// 0xb80
	float field_b84;	// 0xb84
	float field_b88;	// 0xb88, pause after a flash
	int field_b8c;	// 0xb8c, flashes left
	bool field_b90;	// 0xb90
	bool field_b91;	// 0xb91
	lightning_light_e();
	virtual ~lightning_light_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_on; }
	virtual const char *get_classname() { return "lightning_light"; }
	virtual const char *get_default_name() { return "lightning"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_on_value, evd_off_value, evd_periode_min, evd_periode_max, evd_delay_min, evd_delay_max, evd_flashes_min, evd_flashes_max, evd_flash_length, evd_start_on;
	static evalue_def_t *last_evalue_def() { return &evd_start_on; }
};

#endif
