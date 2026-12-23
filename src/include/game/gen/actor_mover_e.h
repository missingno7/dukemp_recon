// actor_mover: layout and slots recovered by tools/classgen.py; the names of the members and of the new methods are ours.
#ifndef GAME_ACTOR_MOVER_E_H
#define GAME_ACTOR_MOVER_E_H
#include "game/gen/actor_model_e.h"

extern const char *classname_actor_mover;

class actor_mover_e : public actor_model_e {	// size 0xb1c
public:
	bool on_ground;	// 0xb00
	bool gravity_disabled;	// 0xb01
	bool gravity_disabled_saved;	// 0xb02
	bool sliding;	// 0xb03
	float friction;	// 0xb04
	float friction_scale;	// 0xb08
	vec4_t ground_plane;	// 0xb0c
	skmod_model_t *sub_3e3e0(const char *shader, const char *path);	// loads a mesh of particles
	actor_mover_e();
	virtual ~actor_mover_e();
	virtual const char *get_classname() { return classname_actor_mover; }
	virtual void c_handler();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_95();
	virtual void vf_96();
	virtual void vf_99(camera_shot_t *shot);
	virtual void apply_acceleration(const vec3_t &acceleration);	// slot 128
	virtual void move_along_ground(const vec3_t &delta);	// slot 129
	virtual void check_ground();	// slot 130
	void apply_friction();
	void apply_gravity();
};

#endif
