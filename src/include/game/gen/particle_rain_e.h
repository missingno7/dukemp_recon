// particle_rain: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PARTICLE_RAIN_E_H
#define GAME_PARTICLE_RAIN_E_H
#include "game/game.h"

extern const char *classname_particle_rain;

class particle_rain_e : public particle_e {	// size 0xb18
public:
	pin_t field_a78;	// 0xa78
	float field_ae0;	// 0xae0
	float field_ae4;	// 0xae4
	vec3_t range_min;	// 0xae8, name ours
	vec3_t range_max;	// 0xaf4, name ours
	int field_b00;	// 0xb00
	float field_b04;	// 0xb04
	bool field_b08;	// 0xb08
	bool field_b09;	// 0xb09
	int field_b0c;	// 0xb0c
	int field_b10;	// 0xb10
	int field_b14;	// 0xb14
	particle_rain_e();
	virtual ~particle_rain_e();
	virtual const char *get_classname() { return classname_particle_rain; }
	virtual const char *get_default_name() { return classname_particle_rain; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	void sub_d6c70();
};

#endif
