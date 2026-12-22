// particle_debris: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PARTICLE_DEBRIS_E_H
#define GAME_PARTICLE_DEBRIS_E_H
#include "game/game.h"

class particle_debris_e : public particle_e {	// size 0xa98
public:
	int field_a78;	// 0xa78
	int field_a7c;	// 0xa7c
	int field_a80;	// 0xa80
	int field_a84;	// 0xa84
	int field_a88;	// 0xa88
	int field_a8c;	// 0xa8c
	int field_a90;	// 0xa90
	bool field_a94;	// 0xa94
	particle_debris_e();
	virtual ~particle_debris_e();
	virtual const char *get_classname() { return "particle_debris"; }
	virtual const char *get_default_name() { return "particle_debris"; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
};

#endif
