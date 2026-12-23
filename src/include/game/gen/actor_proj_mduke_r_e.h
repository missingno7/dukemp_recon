// actor_proj_mduke_r: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_MDUKE_R_E_H
#define GAME_ACTOR_PROJ_MDUKE_R_E_H
#include "game/gen/actor_proj_prpg_e.h"

extern const char *classname_actor_proj_mduke_r;

class actor_proj_mduke_r_e : public actor_proj_prpg_e {	// size 0xc14
public:
	snd_element_t *field_c08;	// 0xc08
	float field_c0c;	// 0xc0c
	float field_c10;	// 0xc10
	actor_proj_mduke_r_e();
	virtual ~actor_proj_mduke_r_e();
	virtual const char *get_classname() { return classname_actor_proj_mduke_r; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	void sub_42cc0(vec3_t &velocity, const vec3_t &direction, float rate, float dt);	// turns velocity
	void sub_491c0(vec3_t &ypr);	// wraps pitch and yaw into -180..180
};

#endif
