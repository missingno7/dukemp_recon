// actor_weap_base: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_BASE_E_H
#define GAME_ACTOR_WEAP_BASE_E_H
#include "game/gen/class_131598.h"
#include "game/weapon_sounds.h"

class actor_debris_e;

extern const char *classname_actor_weap_base;

class actor_weap_base_e : public class_131598 {	// size 0xc68
public:
	weapon_sounds_t sounds;	// 0xbf4
	snd_element_t *dryfire;	// 0xc10
	bool fire;	// 0xc14
	actor_debris_e *smoke;	// 0xc18: child "smokedebris"
	float proj_damage;	// 0xc1c
	float fire_delay;	// 0xc20
	vec3_t smoke_offset;	// 0xc24
	float smoke_dir_offset;	// 0xc30
	vec3_t launch_offset;	// 0xc34
	float launch_dir_offset;	// 0xc40
	int attack_anim;	// 0xc44: variants of the animations
	int field_c48;	// 0xc48: attack, pose.up
	int field_c4c;	// 0xc4c: attack, pose.ladder and pose.ladder_left
	int field_c50;	// 0xc50: idle, pose.ladder and pose.ladder_left
	int field_c54;	// 0xc54: attack, pose.ladder
	int field_c58;	// 0xc58: idle, pose.ladder
	int field_c5c;	// 0xc5c: attack, pose.ladder and pose.ladder_back
	int field_c60;	// 0xc60: idle, pose.ladder and pose.ladder_back
	int idle_kind;	// 0xc64: 0, 1, 2 or -1
	actor_weap_base_e();
	virtual ~actor_weap_base_e();
	virtual const char *get_classname() { return classname_actor_weap_base; }
	virtual const char *get_default_name() { return classname_actor_weap_base; }
	virtual void c_handler();
	void sub_587f0();	// a copy in every weapon
	void sub_550a0();	// a copy in every weapon
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void sub_53c30();
	void sub_53d00();
	void sub_53f00();
};

#endif
