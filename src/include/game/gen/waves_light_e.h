// waves_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_WAVES_LIGHT_E_H
#define GAME_WAVES_LIGHT_E_H
#include "game/game.h"

class waves_light_e : public light_e {	// size 0xb04
public:
	float field_a80;	// 0xa80
	float speed;	// 0xa84
	float wave_size_x;	// 0xa88
	float wave_size_y;	// 0xa8c
	bool start_on;	// 0xa90
	bool wave_out;	// 0xa91
	float min;	// 0xa94
	float max;	// 0xa98
	pin_t activate;	// 0xa9c
	waves_light_e();
	virtual ~waves_light_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_max; }
	virtual const char *get_classname() { return "waves_light"; }
	virtual const char *get_default_name() { return "waves_light"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void update(r_proto_t *const , hbmp_t *, hbmp_t *, const matrix_t &);
	static evalue_def_t evd_speed, evd_start_on, evd_wave_size_x, evd_wave_size_y, evd_wave_out, evd_min, evd_max;
	static evalue_def_t *last_evalue_def() { return &evd_max; }
};

#endif
