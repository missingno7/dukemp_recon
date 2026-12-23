// particle_jetwash: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PARTICLE_JETWASH_E_H
#define GAME_PARTICLE_JETWASH_E_H
#include "game/game.h"

extern const char *classname_particle_jetwash;

class particle_jetwash_e : public particle_e {	// size 0xa84
public:
	float next_time;	// 0xa78 of the next particle; all names of this block are ours
	float rate;	// 0xa7c
	bool active;	// 0xa80
	bool large;	// 0xa81
	particle_jetwash_e();
	virtual ~particle_jetwash_e();
	virtual const char *get_classname() { return classname_particle_jetwash; }
	virtual const char *get_default_name() { return classname_particle_jetwash; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_95(const vec3_t &start);	// slot 95
};

#endif
