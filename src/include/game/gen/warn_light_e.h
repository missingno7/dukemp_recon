// warn_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_WARN_LIGHT_E_H
#define GAME_WARN_LIGHT_E_H
#include "game/game.h"

class warn_light_e : public light_e {	// size 0xb0c
public:
	vec3_t direction;	// 0xa80
	float speed;	// 0xa8c
	bool clockwise;	// 0xa90
	float field_a94;	// 0xa94
	bool start_on;	// 0xa98
	int cone_type;	// 0xa9c
	int rot_axis;	// 0xaa0
	pin_t activate;	// 0xaa4
	warn_light_e();
	virtual ~warn_light_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_rot_axis; }
	virtual const char *get_classname() { return "warn_light"; }
	virtual const char *get_default_name() { return "light_warn"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void pre_draw();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void luminate(unsigned long *, const unsigned long *, const vec3_t *, const vec3_t *, int, const matrix_t &, const vec3_t &, light_qual_t);
	virtual void update(r_proto_t *const , hbmp_t *, hbmp_t *, const matrix_t &);
	static evalue_def_t evd_speed, evd_clockwise, evd_start_on, evd_cone_type, evd_rot_axis;
	static evalue_def_t *last_evalue_def() { return &evd_rot_axis; }
};

#endif
