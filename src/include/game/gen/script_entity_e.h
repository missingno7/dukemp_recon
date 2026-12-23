// script_entity: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SCRIPT_ENTITY_E_H
#define GAME_SCRIPT_ENTITY_E_H
#include "game/game.h"

extern const char *classname_script_entity;

class class_137000;
class utility_track_e;

// Running command of a script; all names ours.
struct script_command_t {	// size 0x30
	float start;	// 0x0
	int index;	// 0x4
	bool triggered;	// 0x8
	skmod_anim_t *anim;	// 0xc
	bool finished;	// 0x10
	float track_time;	// 0x14
	int track_point;	// 0x18
	int track_step;	// 0x1c
	float track_speed;	// 0x20
	vec3_t start_pos;	// 0x24
	script_command_t();	// 0xb38e0
};

class script_entity_e : public object_e {	// size 0xcd4
public:
	bool letterbox;	// 0xa14
	vec3_t *pointlist;	// 0xa18
	int pointlist_count;	// 0xa1c
	dstring_t *entity_name;	// 0xa20
	class_137000 **entities;	// 0xa24
	int entity_name_count;	// 0xa28
	int *target_type;	// 0xa2c
	int target_type_count;	// 0xa30
	dstring_t *target_track;	// 0xa34
	utility_track_e **tracks;	// 0xa38
	int target_track_count;	// 0xa3c
	int *target_point;	// 0xa40
	int target_point_count;	// 0xa44
	vec3_t *target_orient;	// 0xa48
	int target_orient_count;	// 0xa4c
	float *target_time;	// 0xa50
	int target_time_count;	// 0xa54
	bool *ground;	// 0xa58
	int ground_count;	// 0xa5c
	char (*animation)[64];	// 0xa60
	skmod_anim_data_t **animations;	// 0xa64
	int animation_count;	// 0xa68
	int *anim_loop;	// 0xa6c
	int anim_loop_count;	// 0xa70
	int *wait_type;	// 0xa74
	int wait_type_count;	// 0xa78
	float *wait_value;	// 0xa7c
	int wait_value_count;	// 0xa80
	float *run_for;	// 0xa84
	int run_for_count;	// 0xa88
	int *trigger_value;	// 0xa8c
	int trigger_value_count;	// 0xa90
	float *trigger_delay;	// 0xa94
	int trigger_delay_count;	// 0xa98
	bool start_active;	// 0xa9c
	bool skipable;	// 0xa9d
	bool always_play;	// 0xa9e
	bool pending;	// 0xa9f: waits for a free moment to start; names from here to started ours
	bool playing;	// 0xaa0
	int current;	// 0xaa4: next command
	vptrlist_t commands;	// 0xaa8: script_command_t, those that run
	float start_time;	// 0xabc
	float command_time;	// 0xac0: start of the last command
	script_command_t *command;	// 0xac4: the last command
	bool started;	// 0xac8
	pin_t active;	// 0xacc
	pin_t input;	// 0xb34
	pin_t signal;	// 0xb9c
	pin_t finished;	// 0xc04
	pin_t skip;	// 0xc6c
	script_entity_e();
	virtual ~script_entity_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_commandlist; }
	virtual const char *get_classname() { return classname_script_entity; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual const char *get_default_name() { return classname_script_entity; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	void sub_b40f0();
	void send_skip();	// 0xb4110
	void run_script();	// 0xb4140: starts and ends commands
	void move_entities();	// 0xb4a60
	static evalue_def_t evd_letterbox, evd_start_active, evd_skipable, evd_always_play, evd_pointlist, evd_entity_name, evd_target_type, evd_target_track, evd_target_point, evd_target_orient, evd_target_time, evd_animation, evd_ground, evd_anim_loop, evd_wait_type, evd_wait_value, evd_run_for, evd_trigger_value, evd_trigger_delay, evd_commandlist;
	static evalue_def_t *last_evalue_def() { return &evd_commandlist; }
};

#endif
