// jet_exhaust: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_JET_EXHAUST_E_H
#define GAME_JET_EXHAUST_E_H
#include "game/game.h"

extern const char *classname_jet_exhaust;

class jet_exhaust_e : public particle_e {	// size 0xb1c
public:
	pin_t field_a78;	// 0xa78
	vec3_t exhaust_dir;	// 0xae0
	float scale;	// 0xaec
	float density;	// 0xaf0
	char unk_af4[32];
	int field_b14;	// 0xb14: number of particles
	jet_exhaust_e *field_b18;	// 0xb18
	int get_count() const { return field_b14 + (field_b18 ? field_b18->field_b14 : 0); }	// existence and name inferred: 0x4f480
	jet_exhaust_e();
	virtual ~jet_exhaust_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_density; }
	virtual const char *get_classname() { return classname_jet_exhaust; }
	virtual const char *get_default_name() { return classname_jet_exhaust; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	void sub_d2c80();
	static evalue_def_t evd_exhaust_dir, evd_scale, evd_density;
	static evalue_def_t *last_evalue_def() { return &evd_density; }
};

#endif
