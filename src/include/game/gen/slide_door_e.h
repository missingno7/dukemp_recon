// slide_door: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SLIDE_DOOR_E_H
#define GAME_SLIDE_DOOR_E_H
#include "game/gen/class_145ea0.h"

class slide_door_e : public class_145ea0 {	// size 0xf0c
public:
	bool start_open;	// 0xb08
	bool powered_mode;	// 0xb09
	int activation;	// 0xb0c
	float open_distance;	// 0xb10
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
	snd_element_t *field_ec4;	// 0xec4
	snd_element_t *field_ec8;	// 0xec8
	snd_element_t *field_ecc;	// 0xecc
	int field_ed0;	// 0xed0
	float field_ed4;	// 0xed4
	float field_ed8;	// 0xed8
	float field_edc;	// 0xedc
	int field_ee0;	// 0xee0
	int field_ee4;	// 0xee4
	float field_ee8;	// 0xee8
	float field_eec;	// 0xeec
	float field_ef0;	// 0xef0
	int field_ef4;	// 0xef4
	int field_ef8;	// 0xef8
	int field_efc;	// 0xefc
	int field_f00;	// 0xf00
	int field_f04;	// 0xf04
	int field_f08;	// 0xf08
	slide_door_e();
	virtual ~slide_door_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_direction; }
	virtual const char *get_classname() { return "slide_door"; }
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
	static evalue_def_t evd_open_speed, evd_close_speed, evd_open_distance, evd_start_open, evd_powered_mode, evd_activation, evd_auto_close_delay, evd_sound_on_open, evd_sound_on_close, evd_sound_runing, evd_min_sound_dist, evd_max_sound_dist, evd_direction;
	static evalue_def_t *last_evalue_def() { return &evd_direction; }
};

#endif
