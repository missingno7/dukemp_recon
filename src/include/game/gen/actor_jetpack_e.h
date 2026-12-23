// actor_jetpack: the jetpack on the back of the player. Layout and slots recovered by tools/classgen.py; member and method names are ours.
#ifndef GAME_ACTOR_JETPACK_E_H
#define GAME_ACTOR_JETPACK_E_H
#include "game/gen/actor_model_e.h"

class free_light_e;
class particle_jetwash_e;
class particles_e;

extern const char *classname_actor_jetpack;

class actor_jetpack_e : public actor_model_e {	// size 0xbf0
public:
	char unk_b00[4];
	float fuel;	// 0xb04: share of the full tank
	int thrust;	// 0xb08: 1 up, 2 forward
	float up_power;	// 0xb0c
	float forward_power;	// 0xb10
	float up_weight;	// 0xb14
	float forward_weight;	// 0xb18
	actor_model_e *harness;	// 0xb1c
	snd_element_t *sounds[3];	// 0xb20: thrust, thrust before the end of the fuel, end of the fuel
	skmod_anim_data_t *forward_thrust_data;	// 0xb2c
	skmod_anim_data_t *forward_idle_data;	// 0xb30
	skmod_anim_data_t *up_thrust_data;	// 0xb34
	skmod_anim_data_t *up_idle_data;	// 0xb38
	skmod_anim_data_t *extend_data;	// 0xb3c
	skmod_anim_t *forward_thrust;	// 0xb40
	skmod_anim_t *forward_idle;	// 0xb44
	skmod_anim_t *up_thrust;	// 0xb48
	skmod_anim_t *up_idle;	// 0xb4c
	skmod_anim_t *extend;	// 0xb50
	particles_e *smoke;	// 0xb54
	skmod_model_t *wash;	// 0xb58: blast on the ground below
	axial_t wash_axial;	// 0xb5c
	bool wash_visible;	// 0xbdc
	free_light_e *light;	// 0xbe0
	float next_flicker;	// 0xbe4
	bool exploded;	// 0xbe8
	particle_jetwash_e *dust;	// 0xbec
	actor_jetpack_e();
	virtual ~actor_jetpack_e();
	virtual const char *get_classname() { return classname_actor_jetpack; }
	virtual const char *get_default_name() { return classname_actor_jetpack; }
	virtual void c_handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	void detach();	// 0x6d610
	void extend_rockets();	// 0x6d6b0
	void update_wash();	// 0x6d7c0
	void explode();	// 0x6e3d0
};

#endif
