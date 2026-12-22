// particle_dust_gen: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PARTICLE_DUST_GEN_E_H
#define GAME_PARTICLE_DUST_GEN_E_H
#include "game/game.h"

extern const char *classname_particle_dust_gen;

class particle_dust_gen_e : public particle_e {	// size 0xaac
public:
	int particles;	// 0xa78
	int vel_min;	// 0xa7c
	int vel_max;	// 0xa80
	float scale;	// 0xa84
	int yaw_cone;	// 0xa88
	float gravity_scale;	// 0xa8c
	vec3_t part_random;	// 0xa90
	bool face_velocity;	// 0xa9c
	float growth;	// 0xaa0
	int alpha_mask;	// 0xaa4
	float life_time;	// 0xaa8
	particle_dust_gen_e();
	virtual ~particle_dust_gen_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_life_time; }
	virtual const char *get_classname() { return classname_particle_dust_gen; }
	virtual const char *get_default_name() { return classname_particle_dust_gen; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	static evalue_def_t evd_particles, evd_vel_min, evd_vel_max, evd_scale, evd_yaw_cone, evd_gravity_scale, evd_part_random, evd_face_velocity, evd_growth, evd_alpha_mask, evd_life_time;
	static evalue_def_t *last_evalue_def() { return &evd_life_time; }
};

#endif
