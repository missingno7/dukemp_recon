// actor_weap_pbomb: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_PBOMB_E_H
#define GAME_ACTOR_WEAP_PBOMB_E_H
#include "game/gen/class_131108.h"

extern const char *classname_actor_weap_pbomb;
extern const char *classname_explo_effect1;

class actor_weap_pbomb_e : public class_131108 {	// size 0xc4c
public:
	int throw_state;	// 0xbcc: 1 a bomb was thrown, 2 the bombs were set off
	bool release;	// 0xbd0
	int throw_anim;	// 0xbd4: variants of the animations
	int up_throw_anim;	// 0xbd8
	int ladder_left_throw_anim;	// 0xbdc
	int ladder_left_idle_anim;	// 0xbe0
	int ladder_right_throw_anim;	// 0xbe4
	int ladder_right_idle_anim;	// 0xbe8
	int ladder_back_throw_anim;	// 0xbec
	int ladder_back_idle_anim;	// 0xbf0
	int crouch_throw_anim;	// 0xbf4
	int swing_throw_anim;	// 0xbf8
	int idle_kind;	// 0xbfc: 0 left, 1 right, 2 back of a ladder, else -1
	float default_launch;	// 0xc00: when the bomb leaves the hand and when the next one is in it
	float default_return_visible;	// 0xc04
	float crouch_launch;	// 0xc08
	float crouch_return_visible;	// 0xc0c
	float up_launch;	// 0xc10
	float up_return_visible;	// 0xc14
	float ladderback_launch;	// 0xc18
	float ladderback_return_visible;	// 0xc1c
	float ladderleft_launch;	// 0xc20
	float ladderleft_return_visible;	// 0xc24
	float ladderright_launch;	// 0xc28
	float ladderright_return_visible;	// 0xc2c
	float swing_launch;	// 0xc30
	float swing_return_visible;	// 0xc34
	float return_visible;	// 0xc38
	weapon_pose_t throw_pose;	// 0xc3c
	bool empty;	// 0xc43
	float proj_damage;	// 0xc44
	int next_weapon;	// 0xc48: to take when the hand is free, or -1
	actor_weap_pbomb_e();
	virtual ~actor_weap_pbomb_e();
	virtual const char *get_classname() { return classname_actor_weap_pbomb; }
	virtual const char *get_default_name() { return classname_actor_weap_pbomb; }
	virtual void c_handler();
	void sub_550a0();	// a copy in every weapon
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void vf_128();
	virtual void vf_131(int event);
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void check_ammo();
	void run_ladder();
	void run_draw();
	void run_throw();
	void get_throw(int *anim, float *launch, float *visible);
	void throw_bomb();
};

#endif
