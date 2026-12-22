// pendulum: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PENDULUM_E_H
#define GAME_PENDULUM_E_H
#include "game/gen/class_145ea0.h"

class pendulum_e : public class_145ea0 {	// size 0xc08
public:
	bool start_running;	// 0xb08
	float speed;	// 0xb0c
	float max_angle;	// 0xb10
	int direction;	// 0xb14
	bool collision;	// 0xb18
	char unk_b19[19];
	float field_b2c;	// 0xb2c
	int field_b30;	// 0xb30
	int field_b34;	// 0xb34
	pin_t active;	// 0xb38
	pin_t running;	// 0xba0
	pendulum_e();
	virtual ~pendulum_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_collision; }
	virtual const char *get_classname() { return "pendulum"; }
	virtual const char *get_default_name() { return "pendulum"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void update_local_transforms();
	static evalue_def_t evd_direction, evd_speed, evd_start_running, evd_max_angle, evd_collision;
	static evalue_def_t *last_evalue_def() { return &evd_collision; }
};

#endif
