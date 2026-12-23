// actor_weap_x3000: layout and slots recovered by tools/classgen.py; all names of members are ours.
#ifndef GAME_ACTOR_WEAP_X3000_E_H
#define GAME_ACTOR_WEAP_X3000_E_H
#include "game/gen/class_131598.h"

class electric_effect_t;

extern const char *classname_actor_weap_x3000;

class actor_weap_x3000_e : public class_131598 {	// size 0xc48
public:
	snd_element_t *fire_sound;	// 0xbf4
	snd_element_t *idle_sound;	// 0xbf8
	snd_element_t *loop_sound;	// 0xbfc
	vptrlist_t *fingers;	// 0xc00: electric_finger_t, from the weapon to every target
	float next_idle_sound;	// 0xc04
	float next_shake;	// 0xc08
	electric_effect_t **effects;	// 0xc0c: one for every part of the model
	vec3_t **meshes;	// 0xc10: vertices, normals and indices of every part
	int *mesh_sizes;	// 0xc14
	int attack_anim;	// 0xc18: variants of the animations
	int up_attack_anim;	// 0xc1c
	int ladder_left_attack_anim;	// 0xc20
	int ladder_left_idle_anim;	// 0xc24
	int ladder_attack_anim;	// 0xc28
	int ladder_idle_anim;	// 0xc2c
	int ladder_back_attack_anim;	// 0xc30
	int ladder_back_idle_anim;	// 0xc34
	int swing_attack_anim;	// 0xc38
	int crouch_attack_anim;	// 0xc3c
	char unk_c40[4];
	int idle_kind;	// 0xc44: 0, 1, 2 or -1; the constructor does not set it
	actor_weap_x3000_e();
	virtual ~actor_weap_x3000_e();
	virtual const char *get_classname() { return classname_actor_weap_x3000; }
	virtual const char *get_default_name() { return classname_actor_weap_x3000; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_140(const char *key, def_obj_t *def);
	void run_ladder();	// 0x5c820
	void run_attack();	// 0x5c8f0
	void fire();	// 0x5ca30
	void add_finger(vec3_t start, vec3_t end);	// 0x5cbb0
	void run_fingers();	// 0x5ccb0
	void draw_fingers();	// 0x5ce30
	void free_fingers();	// 0x5ce60
	void run_effects();	// 0x5cec0
	void draw_effects(const vec3_t &camera);	// 0x5cf40
};

#endif
