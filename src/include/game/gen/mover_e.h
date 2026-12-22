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
	int way_point_count;	// 0xb2c
	int way_rot_count;	// 0xb30
	int way_curve_count;	// 0xb34
	int way_factor_count;	// 0xb38
	int way_pause_count;	// 0xb3c
	int way_speed_count;	// 0xb40
	int way_loop_count;	// 0xb44
	int way_loop_on_count;	// 0xb48
	int way_ramp_time_count;	// 0xb4c
	bool field_b50;	// 0xb50
	bool field_b51;	// 0xb51
	int field_b54;	// 0xb54
	int start_direction;	// 0xb58
	int speed;	// 0xb5c
	float active_ramp_time;	// 0xb60
	bool way_stop_only;	// 0xb64
	int path_type;	// 0xb68
	int field_b6c;	// 0xb6c
	int movement;	// 0xb70
	pin_t run_to;	// 0xb74
	pin_t active;	// 0xbdc
	pin_t loop_toggle;	// 0xc44
	pin_t reverse;	// 0xcac
	pin_t point_signal;	// 0xd14
	pin_t pos_signal;	// 0xd7c
	pin_t running;	// 0xde4
	int field_e4c;	// 0xe4c
	int field_e50;	// 0xe50
	int field_e54;	// 0xe54
	bool field_e58;	// 0xe58
	int field_e5c;	// 0xe5c
	int field_e60;	// 0xe60
	int field_e64;	// 0xe64
	int field_e68;	// 0xe68
	int field_e6c;	// 0xe6c
	int field_e70;	// 0xe70
	int field_e74;	// 0xe74
	int field_e78;	// 0xe78
	int field_e7c;	// 0xe7c
	int field_e80;	// 0xe80
	int field_e84;	// 0xe84
	int field_e88;	// 0xe88
	int field_e8c;	// 0xe8c
	int field_e90;	// 0xe90
	int field_e94;	// 0xe94
	int field_e98;	// 0xe98
	bool field_e9c;	// 0xe9c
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
	virtual void vf_108();	// slot 108
	virtual void vf_109();	// slot 109
	virtual void vf_110();	// slot 110
	virtual void vf_111(int a1, int a2, int a3);	// slot 111
	virtual float vf_112(int a1, int a2, int a3);	// slot 112
	virtual void vf_113(int a1, int a2, int a3);	// slot 113
	virtual void vf_114(int a1, int a2);	// slot 114
	virtual float vf_115(int a1, int a2);	// slot 115
	virtual void vf_116();	// slot 116
	virtual void vf_117(int a1, int a2, int a3);	// slot 117
	virtual void vf_118(int a1);	// slot 118
	virtual void vf_119();	// slot 119
	virtual float vf_120(int a1);	// slot 120
	static evalue_def_t evd_way_stop_only, evd_speed, evd_active_ramp_time, evd_way_point, evd_way_rot, evd_way_curve, evd_way_factor, evd_way_pause, evd_way_speed, evd_way_loop, evd_way_loop_on, evd_way_ramp_time, evd_movement, evd_path_type, evd_start_direction, evd_path_struct;
	static evalue_def_t *last_evalue_def() { return &evd_path_struct; }
};

#endif
