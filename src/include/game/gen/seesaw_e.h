// seesaw: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_SEESAW_E_H
#define GAME_SEESAW_E_H
#include "game/gen/class_145ea0.h"

extern const char *classname_seesaw;

enum seesaw_target_t {
	SEESAW_OTHER_END,	// from the nearer end to the other one
	SEESAW_BEGIN,
	SEESAW_END,
	SEESAW_MIDDLE
};

class seesaw_e : public class_145ea0 {	// size 0xe90
public:
	int rot_type;	// 0xb08
	vec3_t rot_begin;	// 0xb0c
	vec3_t rot_end;	// 0xb18
	float cycle_time;	// 0xb24
	bool start_active;	// 0xb28
	pin_t active;	// 0xb2c
	pin_t to_begin;	// 0xb94
	pin_t to_end;	// 0xbfc
	pin_t to_middle;	// 0xc64
	pin_t cycling;	// 0xccc
	pin_t on_begin;	// 0xd34
	pin_t on_end;	// 0xd9c
	pin_t on_middle;	// 0xe04
	float start_time;	// 0xe6c: of the current move
	vec3_t rot_middle;	// 0xe70
	vec3_t rot_start;	// 0xe7c: where the seesaw was when a pin moved it
	const vec3_t *from;	// 0xe88: the current move, 0: none
	const vec3_t *to;	// 0xe8c
	seesaw_e();
	virtual ~seesaw_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual const char *get_classname() { return classname_seesaw; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_seesaw; }
	virtual void handler();
	virtual void pre_init();
	virtual void pre_destroy();
	virtual void update_local_transforms();
	void set_rotation(const vec3_t &rotation);	// 0xc2530
	void start(int target);	// 0xc2590
	void arrived();	// 0xc2720
	static evalue_def_t evd_rot_begin, evd_rot_end, evd_cycle_time, evd_rot_type, evd_start_active, evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
