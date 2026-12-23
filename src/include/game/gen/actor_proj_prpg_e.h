// actor_proj_prpg: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_PRPG_E_H
#define GAME_ACTOR_PROJ_PRPG_E_H
#include "game/gen/class_12da78.h"

class jet_exhaust_e;

extern const char *classname_actor_proj_prpg;

class actor_proj_prpg_e : public class_12da78 {	// size 0xc08
public:
	vec3_t field_bd4;	// 0xbd4
	vec3_t launch_position;	// 0xbe0: the path is not traced behind it
	vec3_t trace_offset;	// 0xbec: of the traced path, in the space of the rocket
	jet_exhaust_e *exhaust;	// 0xbf8: child "jet_exhaust"
	snd_element_t *hit_sound;	// 0xbfc
	float time_left;	// 0xc00
	bool exploded;	// 0xc04
	actor_proj_prpg_e();
	virtual ~actor_proj_prpg_e();
	virtual const char *get_classname() { return classname_actor_proj_prpg; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void vf_136(vec3_t position);	// slot 136: explodes
	void sub_42cc0(vec3_t &velocity, const vec3_t &direction, float rate, float dt);	// turns velocity
	void sub_491c0(vec3_t &ypr);	// wraps pitch and yaw into -180..180
};

#endif
