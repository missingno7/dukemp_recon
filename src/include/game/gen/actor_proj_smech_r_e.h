// actor_proj_smech_r: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_SMECH_R_E_H
#define GAME_ACTOR_PROJ_SMECH_R_E_H
#include "game/gen/actor_proj_prpg_e.h"

extern const char *classname_actor_proj_smech_r;

class actor_proj_smech_r_e : public actor_proj_prpg_e {	// size 0xc30
public:
	vec3_t path_position;	// 0xc08: the rocket turns around it
	float spiral_angle;	// 0xc14
	vec3_t direction;	// 0xc18
	float speed;	// 0xc24: after one second
	float start_time;	// 0xc28: of the acceleration, or 0
	snd_element_t *fly_sound;	// 0xc2c
	actor_proj_smech_r_e();
	virtual ~actor_proj_smech_r_e();
	virtual const char *get_classname() { return classname_actor_proj_smech_r; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void apply_acceleration(const vec3_t &acceleration);
};

#endif
