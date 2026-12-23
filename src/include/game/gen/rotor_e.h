// rotor: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ROTOR_E_H
#define GAME_ROTOR_E_H
#include "game/gen/class_145ea0.h"

class rotor_e : public class_145ea0 {	// size 0xc0c
public:
	pin_t active;	// 0xb08
	pin_t running;	// 0xb70
	bool start_running;	// 0xbd8
	float speed;	// 0xbdc
	int axis;	// 0xbe0
	bool clockwise;	// 0xbe4
	bool use_vector;	// 0xbe5
	vec3_t rot_vector;	// 0xbe8
	float start_rotation;	// 0xbf4
	float ramp_time;	// 0xbf8
	bool stop_at_start;	// 0xbfc
	float angle;	// 0xc00, degrees
	float spin;	// 0xc04, current speed	// 0xc04
	float acceleration;	// 0xc08
	rotor_e();
	virtual ~rotor_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_stop_at_start; }
	virtual const char *get_classname() { return "rotor"; }
	virtual const char *get_default_name() { return "rotor"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void update_local_transforms();
	static evalue_def_t evd_position, evd_speed, evd_clockwise, evd_start_running, evd_use_vector, evd_rot_vector, evd_axis, evd_start_rotation, evd_ramp_time, evd_stop_at_start;
	static evalue_def_t *last_evalue_def() { return &evd_stop_at_start; }
};

#endif
