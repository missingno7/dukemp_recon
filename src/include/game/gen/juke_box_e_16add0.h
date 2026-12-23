// juke_box: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_JUKE_BOX_E_16ADD0_H
#define GAME_JUKE_BOX_E_16ADD0_H
#include "game/gen/juke_box_e_178668.h"

class juke_box_e_16add0 : public juke_box_e_178668 {	// size 0x4188
public:
	bool start_active;	// 0x4104
	bool start_fresh;	// 0x4105
	float fade_in_time;	// 0x4108
	float fade_out_time;	// 0x410c
	bool pausable;	// 0x4110
	pin_t active;	// 0x4114
	int full_volume;	// 0x417c: names of these three ours
	float fade_start;	// 0x4180
	snd_element_t *waiting;	// 0x4184: stopped music that starts from the beginning
	juke_box_e_16add0();
	virtual ~juke_box_e_16add0();
	virtual evalue_def_t *get_evalue_root() { return &evd_pausable; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_start_active, evd_start_fresh, evd_fade_in_time, evd_fade_out_time, evd_pausable;
	static evalue_def_t *last_evalue_def() { return &evd_pausable; }
};

#endif
