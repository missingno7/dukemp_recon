// Base of the weapons, an unregistered class; all names are ours.
#ifndef GAME_CLASS_130C50_H
#define GAME_CLASS_130C50_H
#include "game/gen/actor_model_e.h"
#include "game/anim_set.h"
#include "game/object_list.h"

class class_12d858;

// Number of the state and of its animation; the values are the positions in weapon_state_names (weapon_states.h).
enum weapon_state_t {
	WPS_NONE, WPS_IDLE, WPS_UNHOLSTERING, WPS_HOLSTERING, WPS_SPINUP, WPS_SPINDOWN, WPS_ATTACKING, WPS_COUNT
};

// Bits of class_130c50::command and class_130c50::status
enum {
	WPF_DRAWN = 1, WPF_FIRE = 2
};

// Delayed call of vf_131
struct weapon_timer_t {	// size 0xc
	bool active;	// 0x0
	int id;	// 0x4
	float time;	// 0x8
};

// The animation fades out
struct weapon_fade_t {	// size 0x10
	bool active;	// 0x0
	float left;	// 0x4
	float time;	// 0x8
	bool keep_status;	// 0xc
};

// Flash at the muzzle: two triangles
struct weapon_flash_t {	// size 0xac
	c_item_t *shader;	// 0x0
	bool active;	// 0x4
	float end_time;	// 0x8
	vec3_t vertices[6];	// 0xc
	vec2_t texcoords[6];	// 0x54
	unsigned long colors[6];	// 0x84
	vec3_t position;	// 0x9c, relative to the weapon
	bool position_valid;	// 0xa8
};

// How the owner stands
struct weapon_pose_t {	// size 0x7
	bool up;	// 0x0: aims up
	bool crouched;	// 0x1
	bool field_2;	// 0x2
	bool ladder;	// 0x3
	bool ladder_left;	// 0x4
	bool ladder_back;	// 0x5
	bool swinging;	// 0x6
};

class class_130c50 : public actor_model_e {	// size 0xbcc
public:
	int weapon;	// 0xb00: index of the weapon
	int command;	// 0xb04: WPF_*, what the owner wants
	int status;	// 0xb08: WPF_*, what the weapon does
	int old_command;	// 0xb0c
	int state;	// 0xb10: weapon_state_t
	float now;	// 0xb14
	float last_shot;	// 0xb18
	float idle_delay;	// 0xb1c
	anim_desc_t *anim_desc;	// 0xb20
	skmod_anim_t *cur_anim;	// 0xb24: on the model of the owner
	bool anim_done;	// 0xb28
	float anim_end;	// 0xb2c
	anim_set_t *anims;	// 0xb30
	bool anim_stopped;	// 0xb34
	weapon_fade_t fade;	// 0xb38
	vec3_t field_b48;	// 0xb48
	object_list_t<class_12d858> projectiles;	// 0xb54: they know this weapon
	const char *anim_class;	// 0xb80: "single", "heavy" or "throw"
	weapon_pose_t pose;	// 0xb84: how the owner stands
	bool field_b8b;	// 0xb8b
	bool field_b8c;	// 0xb8c: no more animations
	weapon_timer_t timers[5];	// 0xb90
	double get_time() const { return server->loc_time; }	// existence and name inferred, as in class_12d858
	class_130c50();
	virtual ~class_130c50();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_128();	// slot 128
	virtual void vf_129();	// slot 129
	virtual void vf_130();	// slot 130
	virtual void vf_131(int a1);	// slot 131
	virtual void vf_132(vec3_t *dir);	// slot 132
	virtual void vf_133(vec3_t *out, const vec3_t &offset);	// slot 133
	virtual void vf_134(vec3_t *out, const vec3_t &offset);	// slot 134
	virtual bool vf_135(int id, int variant = 0, float speed = 1.0f, float a4 = -1.0f, float a5 = -1.0f, float priority = -1.0f);	// slot 135
	virtual float vf_136();	// slot 136
	virtual void vf_137();	// slot 137
	virtual void vf_138();	// slot 138
	virtual void vf_139(float time, bool keep_status);	// slot 139
	virtual void vf_140(const char *key, def_obj_t *def);	// slot 140
	virtual void vf_141(weapon_flash_t *flash);	// slot 141
	virtual skmod_model_t *vf_142();	// slot 142
	virtual int vf_143(const char *name);	// slot 143
	virtual void vf_144(anim_set_t *set, const char *section);	// slot 144
	void sub_508f0(vec3_t *pos);
	void sub_50f50(float delay, int id);	// starts a timer
	int sub_50fa0();	// free timer or -1
	void sub_50fc0(float time);	// runs the timers
	void sub_51000(class_12d858 *projectile);
	void sub_51040(class_12d858 *projectile);
	bool sub_51070(class_12d858 *projectile);
	void sub_510b0();	// the projectiles forget this weapon
	class_137000 *sub_510f0();	// owner, if it is an actor
	void sub_51110(const char *section);	// reads the properties of the weapon
	void sub_51520();	// state of the player that owns the weapon
	void sub_516b0(vec3_t *velocity);
	void sub_51730();
	void sub_550a0();
	void sub_587f0();
	void sub_66030(const char *a1, int a2);
};

#endif
