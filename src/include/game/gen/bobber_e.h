// bobber: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOBBER_E_H
#define GAME_BOBBER_E_H
#include "game/gen/class_145ea0.h"

extern const char *classname_bobber;

class bobber_e : public class_145ea0 {	// size 0xb98
public:
	float field_b08;	// 0xb08
	float field_b0c;	// 0xb0c
	int field_b10;	// 0xb10
	float field_b14;	// 0xb14
	float field_b18;	// 0xb18
	float field_b1c;	// 0xb1c
	float frequency;	// 0xb20
	float amplitude;	// 0xb24
	float phase;	// 0xb28
	bool start_active;	// 0xb2c
	pin_t field_b30;	// 0xb30
	bobber_e();
	virtual ~bobber_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual const char *get_classname() { return classname_bobber; }
	virtual const char *get_default_name() { return classname_bobber; }
	virtual void handler();
	virtual void init();
	virtual void draw(const vec3_t &);
	static evalue_def_t evd_frequency, evd_amplitude, evd_phase, evd_start_active, evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
