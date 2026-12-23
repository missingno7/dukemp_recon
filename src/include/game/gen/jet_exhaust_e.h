// jet_exhaust: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_JET_EXHAUST_E_H
#define GAME_JET_EXHAUST_E_H
#include "game/game.h"

extern const char *classname_jet_exhaust;

class jet_exhaust_e : public particle_e {	// size 0xb1c
public:
	pin_t active;	// 0xa78
	vec3_t exhaust_dir;	// 0xae0
	float scale;	// 0xaec
	float density;	// 0xaf0
	bool first;	// 0xaf4
	vec3_t last_pos;	// 0xaf8
	float time_left;	// 0xb04
	float interval;	// 0xb08
	float particle_life;	// 0xb0c
	float particle_spin;	// 0xb10
	int field_b14;	// 0xb14
	jet_exhaust_e *smoke;	// 0xb18, a second one for the smoke
	int get_count() const { return field_b14 + (smoke ? smoke->field_b14 : 0); }	// existence and name inferred: 0x4f480
	jet_exhaust_e();
	virtual ~jet_exhaust_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_density; }
	virtual const char *get_classname() { return classname_jet_exhaust; }
	virtual const char *get_default_name() { return classname_jet_exhaust; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	void add_particle();	// 0xd2900
	void move_particles();	// 0xd2c80
	static evalue_def_t evd_exhaust_dir, evd_scale, evd_density;
	static evalue_def_t *last_evalue_def() { return &evd_density; }
};

#endif
