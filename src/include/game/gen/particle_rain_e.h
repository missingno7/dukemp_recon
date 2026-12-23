// particle_rain: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PARTICLE_RAIN_E_H
#define GAME_PARTICLE_RAIN_E_H
#include "game/game.h"

static const char *classname_particle_rain = "particle_rain";	// as classname_area_rain

class particle_rain_e : public particle_e {	// size 0xb18
public:
	pin_t field_a78;	// 0xa78
	float field_ae0;	// 0xae0
	float floor;	// 0xae4, name ours
	vec3_t range_min;	// 0xae8, name ours
	vec3_t range_max;	// 0xaf4, name ours
	float delta;	// 0xb00 time of the frame, name ours
	float phase_time;	// 0xb04, name ours
	bool rising;	// 0xb08, name ours
	bool field_b09;	// 0xb09
	int ramp_up;	// 0xb0c seconds, name ours
	int ramp_down;	// 0xb10 seconds, name ours
	int speed;	// 0xb14, name ours
	particle_rain_e();
	virtual ~particle_rain_e();
	virtual const char *get_classname();
	virtual const char *get_default_name() { return classname_particle_rain; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	void sub_d6c70();
};

#endif
