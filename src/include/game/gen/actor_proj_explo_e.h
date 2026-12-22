// actor_proj_explo: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_EXPLO_E_H
#define GAME_ACTOR_PROJ_EXPLO_E_H
#include "game/gen/class_12d858.h"

class actor_proj_explo_e : public class_12d858 {	// size 0xbd0
public:
	char unk_b28[152];
	float field_bc0;	// 0xbc0
	float field_bc4;	// 0xbc4
	char unk_bc8[8];
	actor_proj_explo_e();
	virtual ~actor_proj_explo_e();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_131(int a1, int a2);
};

#endif
