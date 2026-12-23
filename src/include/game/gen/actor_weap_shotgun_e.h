// actor_weap_shotgun: layout and slots recovered by tools/classgen.py; all names of members are ours.
#ifndef GAME_ACTOR_WEAP_SHOTGUN_E_H
#define GAME_ACTOR_WEAP_SHOTGUN_E_H
#include "game/gen/class_131598.h"

class actor_debris_e;

extern const char *classname_actor_weap_shotgun;

class actor_weap_shotgun_e : public class_131598 {	// size 0xd28
public:
	float dryfire_delay;	// 0xbf4
	float attack_end;	// 0xbf8: time, 0 if the weapon is lowered
	snd_element_t *attack_sound;	// 0xbfc
	snd_element_t *dryfire;	// 0xc00
	snd_element_t *pump_sound;	// 0xc04
	skmod_anim_data_t *pump_anim;	// 0xc08: for the model of the weapon
	bool shot_ready;	// 0xc0c: timer 0 ended
	actor_debris_e *casings;	// 0xc10: child "casingdebris"
	actor_debris_e *smoke;	// 0xc14: child "smokedebris"
	float proj_damage;	// 0xc18
	float auto_fire_time;	// 0xc1c
	vec3_t smoke_offset;	// 0xc20
	float smoke_dir_offset;	// 0xc2c
	vec3_t launch_offset;	// 0xc30
	float launch_dir_offset;	// 0xc3c
	vec3_t casing_offset;	// 0xc40
	float casing_dir_offset;	// 0xc4c
	weapon_flash_t flash;	// 0xc50
	int attack_anim;	// 0xcfc: variants of the animations
	int up_attack_anim;	// 0xd00
	int ladder_left_attack_anim;	// 0xd04
	int ladder_left_idle_anim;	// 0xd08
	int ladder_attack_anim;	// 0xd0c
	int ladder_idle_anim;	// 0xd10
	int ladder_back_attack_anim;	// 0xd14
	int ladder_back_idle_anim;	// 0xd18
	int swing_attack_anim;	// 0xd1c
	int crouch_attack_anim;	// 0xd20
	int idle_kind;	// 0xd24: 0, 1, 2 or -1
	actor_weap_shotgun_e();
	virtual ~actor_weap_shotgun_e();
	virtual const char *get_classname() { return classname_actor_weap_shotgun; }
	virtual const char *get_default_name() { return classname_actor_weap_shotgun; }
	virtual void c_handler();
	void sub_587f0();	// a copy in every weapon
	void sub_550a0();	// a copy in every weapon
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_131(int event);
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void run_ladder();	// 0x5b830
	void run_attack();	// 0x5b940
	void fire();	// 0x5bb30
};

#endif
