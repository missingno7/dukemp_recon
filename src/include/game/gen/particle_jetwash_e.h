// particle_jetwash: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PARTICLE_JETWASH_E_H
#define GAME_PARTICLE_JETWASH_E_H
#include "game/game.h"

extern const char *classname_particle_jetwash;

class particle_jetwash_e : public particle_e {	// size 0xa84
public:
	int field_a78;	// 0xa78
	float field_a7c;	// 0xa7c
	bool field_a80;	// 0xa80
	bool field_a81;	// 0xa81
	particle_jetwash_e();
	virtual ~particle_jetwash_e();
	virtual const char *get_classname() { return classname_particle_jetwash; }
	virtual const char *get_default_name() { return classname_particle_jetwash; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_95(const vec3_t &a1);	// slot 95
};

#endif
