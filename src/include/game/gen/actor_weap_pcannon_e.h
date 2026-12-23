// actor_weap_pcannon: layout and slots recovered by tools/classgen.py; all names of members are ours.
#ifndef GAME_ACTOR_WEAP_PCANNON_E_H
#define GAME_ACTOR_WEAP_PCANNON_E_H
#include "game/gen/class_131598.h"

extern const char *classname_actor_weap_pcannon;

class actor_proj_plasma_e;

// Ring of values; nothing in the program reads it
struct pcannon_samples_t {	// size 0x1c, names ours
	float values[5];	// 0x0
	int pos;	// 0x14
	int size;	// 0x18
	pcannon_samples_t() { memset(values, 0, sizeof(values)); pos = 0; size = 5; }
};

class actor_weap_pcannon_e : public class_131598 {	// size 0xccc
public:
	float charge_time;	// 0xbf4: how long the owner charges
	pcannon_samples_t samples;	// 0xbf8
	snd_element_t *dryfire;	// 0xc14
	snd_element_t *charge_sound;	// 0xc18
	snd_element_t *attack_sound;	// 0xc1c
	snd_element_t *discharge_sound;	// 0xc20
	bool field_c24;	// 0xc24
	skmod_anim_data_t *open_anim;	// 0xc28
	skmod_anim_data_t *closed_anim;	// 0xc2c
	skmod_anim_data_t *opening_anim;	// 0xc30
	skmod_anim_data_t *closing_anim;	// 0xc34
	skmod_anim_t *chamber_anim;	// 0xc38: runs on the model of the weapon
	skmod_anim_data_t *chamber_data;	// 0xc3c: data of chamber_anim
	char unk_c40[1];
	bool discharged;	// 0xc41: the ammunition ran out while charging
	float proj_damage;	// 0xc44: with a full charge
	float proj_min_damage;	// 0xc48
	float proj_ammo_min;	// 0xc4c
	float proj_ammo_rate;	// 0xc50
	float ammo_charge;	// 0xc54: charge of one round
	int idle_kind;	// 0xc58: 0-2 on a ladder, else -1
	int charge_anim;	// 0xc5c: the rest are variants of WPS_ATTACKING
	int up_charge_anim;	// 0xc60
	int ladder_right_charge_anim;	// 0xc64
	int ladder_left_charge_anim;	// 0xc68
	int ladder_back_charge_anim;	// 0xc6c
	int swing_charge_anim;	// 0xc70
	int ladder_right_idle_anim;	// 0xc74
	int ladder_left_idle_anim;	// 0xc78
	int ladder_back_idle_anim;	// 0xc7c
	int attack_anim;	// 0xc80
	int weak_attack_anim;	// 0xc84
	int up_attack_anim;	// 0xc88
	int up_weak_attack_anim;	// 0xc8c
	int ladder_left_attack_anim;	// 0xc90
	int ladder_right_attack_anim;	// 0xc94
	int ladder_left_weak_attack_anim;	// 0xc98
	int ladder_right_weak_attack_anim;	// 0xc9c
	int ladder_back_attack_anim;	// 0xca0
	int ladder_back_weak_attack_anim;	// 0xca4
	int crouch_attack_anim;	// 0xca8
	int crouch_weak_attack_anim;	// 0xcac
	int swing_attack_anim;	// 0xcb0
	int swing_weak_attack_anim;	// 0xcb4
	int cur_charge_anim;	// 0xcb8
	float charge;	// 0xcbc: 0 to 1
	float wanted_charge;	// 0xcc0
	float next_shake;	// 0xcc4
	float cooldown;	// 0xcc8
	actor_weap_pcannon_e();
	virtual ~actor_weap_pcannon_e();
	virtual const char *get_classname() { return classname_actor_weap_pcannon; }
	virtual const char *get_default_name() { return classname_actor_weap_pcannon; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void run_ladder();	// 0x58720
	void run();	// 0x588a0
	void launch(const vec3_t &pos, const vec3_t &dir);	// 0x590f0
	actor_proj_plasma_e *new_projectile();	// 0x59790
	void get_launch_velocity(vec3_t *velocity, const vec3_t &dir);	// 0x599c0
	void run_charge_anim();	// 0x59b70
};

#endif
