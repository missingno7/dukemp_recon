// boss_porkchopper_child: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_PORKCHOPPER_CHILD_E_H
#define GAME_BOSS_PORKCHOPPER_CHILD_E_H
#include "game/gen/actor_mover_e.h"

class boss_porkchopper_e;

extern const char *classname_boss_porkchopper_child;

class boss_porkchopper_child_e : public actor_mover_e {	// size 0xb38
public:
	boss_porkchopper_e *parent;	// 0xb1c
	vec3_t center;	// 0xb20
	int center_bone;	// 0xb2c
	float hit;	// 0xb30
	float hit_damage;	// 0xb34
	boss_porkchopper_child_e();
	virtual ~boss_porkchopper_child_e();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual const vec3_t &get_world_pos();
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	void spawn_bolt(int bone, float radius, float duration);	// 0x12470
	void explode(int bone);	// 0x12540
};

#endif
