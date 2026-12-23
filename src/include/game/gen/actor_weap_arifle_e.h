// actor_weap_arifle: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_ARIFLE_E_H
#define GAME_ACTOR_WEAP_ARIFLE_E_H
#include "game/gen/class_131598.h"

class actor_debris_e;

extern const char *classname_actor_weap_arifle;

class actor_weap_arifle_e : public class_131598 {	// size 0xd78
public:
	float spin;	// 0xbf4: seconds of spinning
	bool spun_up;	// 0xbf8
	float spin_up_time;	// 0xbfc
	snd_element_t *attack_loop;	// 0xc00
	snd_element_t *attack_end;	// 0xc04
	int loop_state;	// 0xc08: of the sound; 1 start, 2 plays, 3 and 4 stop
	snd_element_t *dryfire;	// 0xc0c
	snd_element_t *spin_up_sound;	// 0xc10
	snd_element_t *spin_down_sound;	// 0xc14
	bool spinning;	// 0xc18
	float next_dryfire;	// 0xc1c
	float loop_stop_time;	// 0xc20
	int rounds;	// 0xc24: to be shot in this frame
	int rounds_per_sec;	// 0xc28
	int burst;	// 0xc2c: rounds that follow when the trigger is released
	actor_debris_e *casings;	// 0xc30: child "casingdebris"
	actor_debris_e *smoke;	// 0xc34: child "smokedebris"
	weapon_flash_t flash;	// 0xc38
	float proj_damage;	// 0xce4
	float shot_time;	// 0xce8
	vec3_t smoke_offset;	// 0xcec
	float smoke_dir_offset;	// 0xcf8
	vec3_t launch_offset;	// 0xcfc
	float launch_dir_offset;	// 0xd08
	vec3_t casing_offset;	// 0xd0c
	float casing_dir_offset;	// 0xd18
	float cone_ang_start;	// 0xd1c
	float cone_ang_end;	// 0xd20
	float cone_ang_time;	// 0xd24
	float cone_time;	// 0xd28: left
	int attack_anim;	// 0xd2c: variants of the animations
	int field_d30;	// 0xd30: attack, pose.up
	int field_d34;	// 0xd34: attack, pose.ladder and pose.ladder_left
	int field_d38;	// 0xd38: idle, pose.ladder and pose.ladder_left
	int field_d3c;	// 0xd3c: attack, pose.ladder
	int field_d40;	// 0xd40: idle, pose.ladder
	int field_d44;	// 0xd44: attack, pose.ladder and pose.ladder_back
	int field_d48;	// 0xd48: idle, pose.ladder and pose.ladder_back
	int field_d4c;	// 0xd4c: attack, pose.swinging
	int field_d50;	// 0xd50: attack, pose.crouched
	char unk_d54[4];
	int field_d58;	// 0xd58
	int field_d5c;	// 0xd5c
	int idle_kind;	// 0xd60: 0, 1, 2 or -1
	double flare_end;	// 0xd68
	skmod_model_t *flare;	// 0xd70
	int attack_variant()
	{
		int variant = attack_anim;
		if (pose.ladder == true) {
			if (pose.ladder_back == true)
				variant = field_d44;
			else if (pose.ladder_left == true)
				variant = field_d34;
			else
				variant = field_d3c;
		} else if (pose.swinging == true) {
			variant = field_d4c;
		} else if (pose.up == true) {
			variant = field_d30;
		} else if (pose.crouched == true) {
			variant = field_d50;
		}
		return variant;
	}
	actor_weap_arifle_e();
	virtual ~actor_weap_arifle_e();
	virtual const char *get_classname() { return classname_actor_weap_arifle; }
	virtual const char *get_default_name() { return classname_actor_weap_arifle; }
	virtual void c_handler();
	void sub_56160();	// a copy in every weapon
	void sub_550a0();	// a copy in every weapon
	virtual void init();
	virtual void post_init();
	virtual void pre_destroy();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	virtual void vf_146(vec3_t *out, const vec3_t &offset);	// slot 146
	void sub_52370();
	void sub_52440();
	void sub_52740();
	void sub_52800();
	void sub_52bf0(int count);
	void sub_53300();
	void sub_53570();
};

#endif
