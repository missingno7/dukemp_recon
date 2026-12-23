// hinged_door: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_HINGED_DOOR_E_H
#define GAME_HINGED_DOOR_E_H
#include "game/gen/class_145ea0.h"

class hinged_door_e : public class_145ea0 {	// size 0xf74
public:
	bool start_open;	// 0xb08
	bool powered_mode;	// 0xb09
	int activation;	// 0xb0c
	float open_angle;	// 0xb10
	float open_speed;	// 0xb14
	float close_speed;	// 0xb18
	float auto_close_delay;	// 0xb1c
	int direction;	// 0xb20
	float min_sound_dist;	// 0xb24
	float max_sound_dist;	// 0xb28
	char sound_on_open[64];	// 0xb2c
	char sound_on_close[64];	// 0xb6c
	char sound_runing[64];	// 0xbac
	pin_t running;	// 0xbec
	pin_t opened;	// 0xc54
	pin_t closed;	// 0xcbc
	pin_t open_scale;	// 0xd24
	pin_t open;	// 0xd8c
	pin_t close;	// 0xdf4
	pin_t locked;	// 0xe5c
	pin_t toggle;	// 0xec4
	snd_element_t *running_sound;	// 0xf2c
	snd_element_t *open_sound;	// 0xf30
	snd_element_t *close_sound;	// 0xf34
	unsigned int last_scale;	// 0xf38
	vec3_t axis;	// 0xf3c
	float move_time;	// 0xf48
	int move;	// 0xf4c: -1 none, 0 closes, 1 opens
	vec3_t open_rotation;	// 0xf50
	vec3_t closed_rotation;	// 0xf5c
	vec3_t sound_pos;	// 0xf68
	hinged_door_e();
	virtual ~hinged_door_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_direction; }
	virtual const char *get_classname() { return "hinged_door"; }
	virtual const char *get_default_name() { return "door"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void use(entity_t *);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void update_local_transforms();
	virtual void touch(colldesc_t *);
	void set_closed(float *part);	// 0x111220, names ours
	void set_opened(float *part);	// 0x1112d0
	void set_running();	// 0x111380
	void turn(const float *part);	// 0x111400
	static evalue_def_t evd_open_speed, evd_close_speed, evd_open_angle, evd_start_open, evd_powered_mode, evd_activation, evd_auto_close_delay, evd_sound_on_open, evd_sound_on_close, evd_sound_runing, evd_min_sound_dist, evd_max_sound_dist, evd_direction;
	static evalue_def_t *last_evalue_def() { return &evd_direction; }
};

#endif
