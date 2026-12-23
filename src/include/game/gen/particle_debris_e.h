// particle_debris: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PARTICLE_DEBRIS_E_H
#define GAME_PARTICLE_DEBRIS_E_H
#include "game/game.h"

class particle_debris_e : public particle_e {	// size 0xa98
public:
	float floor;	// 0xa78 particles below it are freed; all names of this block are ours
	vec3_t range_min;	// 0xa7c
	vec3_t range_max;	// 0xa88
	bool active;	// 0xa94
	particle_debris_e();
	virtual ~particle_debris_e();
	virtual const char *get_classname() { return "particle_debris"; }
	virtual const char *get_default_name() { return "particle_debris"; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
};

#endif
