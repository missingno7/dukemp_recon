// boss_porkchopper_child: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_PORKCHOPPER_CHILD_E_H
#define GAME_BOSS_PORKCHOPPER_CHILD_E_H
#include "game/gen/actor_mover_e.h"

class boss_porkchopper_child_e : public actor_mover_e {	// size 0xb38
public:
	int field_b1c;	// 0xb1c
	char unk_b20[12];
	int field_b2c;	// 0xb2c
	int field_b30;	// 0xb30
	int field_b34;	// 0xb34
	boss_porkchopper_child_e();
	virtual ~boss_porkchopper_child_e();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual const vec3_t &get_world_pos();
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
};

#endif
