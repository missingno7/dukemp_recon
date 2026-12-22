// spot_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SPOT_LIGHT_E_H
#define GAME_SPOT_LIGHT_E_H
#include "game/game.h"

class spot_light_e : public light_e {	// size 0xaec
public:
	bool start_on;	// 0xa80
	pin_t activate;	// 0xa84
	spot_light_e();
	virtual ~spot_light_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_on; }
	virtual const char *get_classname() { return "spot_light"; }
	virtual const char *get_default_name() { return "spot_light"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void pre_draw();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void luminate(unsigned long *, const unsigned long *, const vec3_t *, const vec3_t *, int, const matrix_t &, const vec3_t &, light_qual_t);
	virtual void update(r_proto_t *const , hbmp_t *, hbmp_t *, const matrix_t &);
	static evalue_def_t evd_rotation, evd_start_on;
	static evalue_def_t *last_evalue_def() { return &evd_start_on; }
};

#endif
