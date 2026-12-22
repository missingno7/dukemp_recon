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
	snd_element_t *field_f2c;	// 0xf2c
	snd_element_t *field_f30;	// 0xf30
	snd_element_t *field_f34;	// 0xf34
	int field_f38;	// 0xf38
	float field_f3c;	// 0xf3c
	float field_f40;	// 0xf40
	float field_f44;	// 0xf44
	int field_f48;	// 0xf48
	int field_f4c;	// 0xf4c
	float field_f50;	// 0xf50
	float field_f54;	// 0xf54
	float field_f58;	// 0xf58
	int field_f5c;	// 0xf5c
	int field_f60;	// 0xf60
	int field_f64;	// 0xf64
	int field_f68;	// 0xf68
	int field_f6c;	// 0xf6c
	int field_f70;	// 0xf70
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
	void sub_111220(int a1);
	void sub_111380();
	static evalue_def_t evd_open_speed, evd_close_speed, evd_open_angle, evd_start_open, evd_powered_mode, evd_activation, evd_auto_close_delay, evd_sound_on_open, evd_sound_on_close, evd_sound_runing, evd_min_sound_dist, evd_max_sound_dist, evd_direction;
	static evalue_def_t *last_evalue_def() { return &evd_direction; }
};

#endif
