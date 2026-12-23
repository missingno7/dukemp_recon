// security_camera: layout and slots recovered by tools/classgen.py; the names that no value record has are ours.
#ifndef GAME_SECURITY_CAMERA_E_H
#define GAME_SECURITY_CAMERA_E_H
#include "game/gen/class_137000.h"

extern const char *classname_security_camera;

class security_camera_e : public class_137000 {	// size 0xb94
public:
	pin_t active;	// 0xa64
	pin_t any_key;	// 0xacc
	float time_out;	// 0xb34
	bool no_control;	// 0xb38
	bool manual_release;	// 0xb39
	bool start_active;	// 0xb3a
	dstring_t follow;	// 0xb3c
	vec3_t follow_offset;	// 0xb40
	bool overlay;	// 0xb4c
	bool overlay_any_key;	// 0xb4d
	dstring_t overlay_script;	// 0xb50
	float release_time;	// 0xb54
	vec3_t camera_target;	// 0xb58
	vec3_t camera_pos;	// 0xb64
	vec3_t old_target;	// 0xb70
	vec3_t old_pos;	// 0xb7c
	vec3_t last_position;	// 0xb88
	security_camera_e();
	virtual ~security_camera_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_follow_offset; }
	virtual const char *get_classname() { return classname_security_camera; }
	virtual const char *get_default_name() { return classname_security_camera; }
	virtual void c_handler();
	virtual void system();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void process_input(int);
	virtual void build_camera_matrices(matrix_t *, matrix_t *);
	double get_time() const { return server->loc_time; }	// existence and name inferred: 0x73e90
	void show_overlay(bool show, bool switch_view);	// 0x736c0
	void follow_target(entity_t *target, bool snap);	// 0x737f0
	static evalue_def_t evd_rotation, evd_time_out, evd_start_active, evd_no_control, evd_manual_release, evd_overlay, evd_overlay_any_key, evd_overlay_script, evd_follow, evd_follow_offset;
	static evalue_def_t *last_evalue_def() { return &evd_follow_offset; }
};

#endif
