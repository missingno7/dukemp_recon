// mover: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MOVER_E_H
#define GAME_MOVER_E_H
#include "game/gen/class_145ea0.h"

class mover_e : public class_145ea0 {	// size 0xea0
public:
	vec3_t *way_point;	// 0xb08
	vec3_t *way_rot;	// 0xb0c
	vec3_t *way_curve;	// 0xb10
	float *way_factor;	// 0xb14
	float *way_pause;	// 0xb18
	int *way_speed;	// 0xb1c
	int *way_loop;	// 0xb20
	bool *way_loop_on;	// 0xb24
	float *way_ramp_time;	// 0xb28
	unsigned int way_point_count;	// 0xb2c
	unsigned int way_rot_count;	// 0xb30
	unsigned int way_curve_count;	// 0xb34
	unsigned int way_factor_count;	// 0xb38
	unsigned int way_pause_count;	// 0xb3c
	unsigned int way_speed_count;	// 0xb40
	unsigned int way_loop_count;	// 0xb44
	unsigned int way_loop_on_count;	// 0xb48
	unsigned int way_ramp_time_count;	// 0xb4c
	bool no_push;	// 0xb50
	bool start_running;	// 0xb51
	int start_point;	// 0xb54
	int start_direction;	// 0xb58
	int speed;	// 0xb5c
	float active_ramp_time;	// 0xb60
	bool way_stop_only;	// 0xb64
	int path_type;	// 0xb68
	int orientation;	// 0xb6c: 0 none, 1 way_rot, 2 along the path
	int movement;	// 0xb70
	pin_t run_to;	// 0xb74
	pin_t active;	// 0xbdc
	pin_t loop_toggle;	// 0xc44
	pin_t reverse;	// 0xcac
	pin_t point_signal;	// 0xd14
	pin_t pos_signal;	// 0xd7c
	pin_t running;	// 0xde4
	// The names from here on are ours.
	int cur_point;	// 0xe4c
	int next_point;	// 0xe50
	int target_point;	// 0xe54: from run_to, -1: none
	bool ascending;	// 0xe58
	float move_time;	// 0xe5c: since cur_point
	float pause_start;	// 0xe60: 0: no pause
	vec3_t way_rotation;	// 0xe64
	vec3_t way_position;	// 0xe70
	float ramp;	// 0xe7c: part of the full speed
	float last_ramp;	// 0xe80
	mover_e *path;	// 0xe84: the mover whose way is used
	float *lengths;	// 0xe88: length of the way between every two points
	float total_length;	// 0xe8c
	vec3_t velocity;	// 0xe90
	bool jumped;	// 0xe9c: movement "teleport" went to the other end
	mover_e();
	virtual ~mover_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_path_struct; }
	virtual const char *get_classname() { return "mover"; }
	virtual bool edit_evalue_valid(evalue_def_t *);
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual const char *get_default_name() { return "mover"; }
	virtual void handler();
	virtual void system();
	virtual void pre_init();
	virtual void post_init();
	virtual void pre_destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void update_local_transforms();
	virtual void vf_108();	// slot 108: signals run_to, loop_toggle, reverse
	virtual void vf_109();	// slot 109: ramp
	virtual bool vf_110();	// slot 110: moves, true: reached a point
	virtual void vf_111(int from, int to, float dist);	// slot 111: position and rotation
	virtual float vf_112(int from, int to, float time);	// slot 112: distance
	virtual float vf_113(int from, int to, float dist);	// slot 113: time
	virtual float vf_114(int from, int to);	// slot 114: length of the way
	virtual float vf_115(int from, int to);	// slot 115: the same from the table
	virtual void vf_116();	// slot 116: a point is reached
	virtual void vf_117(int *from, int *to, int dir);	// slot 117: next point
	virtual void vf_118(int point);	// slot 118
	virtual void vf_119();	// slot 119: reverse
	virtual float vf_120(int point);	// slot 120: ramp time
	static evalue_def_t evd_start_point, evd_orientation, evd_rotation, evd_no_push, evd_start_running, evd_way_stop_only, evd_speed, evd_active_ramp_time, evd_way_point, evd_way_rot, evd_way_curve, evd_way_factor, evd_way_pause, evd_way_speed, evd_way_loop, evd_way_loop_on, evd_way_ramp_time, evd_movement, evd_path_type, evd_start_direction, evd_path_struct;
	static evalue_def_t *last_evalue_def() { return &evd_path_struct; }
};

#endif
