// game_track: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_GAME_TRACK_E_H
#define GAME_GAME_TRACK_E_H
#include "game/gen/class_138490.h"

extern const char *classname_game_track;

class game_track_e : public class_138490 {	// size 0xb38
public:
	vec3_t *route_point;	// 0xaf8
	int route_point_count;	// 0xafc
	vec3_t *route_dir;	// 0xb00
	int route_dir_count;	// 0xb04
	vec3_t *camera_offset;	// 0xb08
	int camera_offset_count;	// 0xb0c
	bool *no_offset;	// 0xb10
	int no_offset_count;	// 0xb14
	vec3_t *add_offset;	// 0xb18
	int add_offset_count;	// 0xb1c
	int sync_cameras;	// 0xb20
	bool looped;	// 0xb24
	void *field_b28;	// 0xb28
	void *field_b2c;	// 0xb2c
	int field_b30;	// 0xb30
	bool field_b34;	// 0xb34
	game_track_e();
	virtual ~game_track_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_track; }
	virtual const char *get_classname() { return classname_game_track; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual void edit_init();
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual unsigned int edit_camera_ctrl();
	virtual bool edit_get_camera(vec3_t *, vec3_t *, float *, float);
	virtual const char *get_default_name() { return classname_game_track; }
	virtual void handler();
	virtual void pre_init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual int vf_112();
	virtual void vf_113(class_137378 *a1, vec3_t *a2);
	virtual bool vf_114(class_137378 *a1, vec3_t *a2);
	virtual bool vf_115(class_137378 *a1);
	virtual void vf_116(class_137378 *a1);
	virtual void vf_117(vec3_t *a1, class_137378 *a2);
	virtual void vf_118(vec3_t *a1, const vec3_t &a2);
	virtual void vf_119(class_137378 *a1, camera_shot_t *a2);
	virtual void vf_120();
	virtual bool vf_121(class_137378 *a1);
	virtual bool vf_122(int a1, float *a2, float *a3, bool *a4);
	virtual void vf_123(vec3_t *a1);
	virtual void vf_124(int a1, int a2, int a3, int a4);	// slot 124
	virtual void vf_125(int a1, int a2, int a3, int a4);	// slot 125
	void sub_95410(int a1, int a2, int a3, int a4);
	void sub_95590(int a1, int a2, int a3);
	static evalue_def_t evd_route_point, evd_route_dir, evd_camera_offset, evd_no_offset, evd_add_offset, evd_sync_cameras, evd_looped, evd_track;
	static evalue_def_t *last_evalue_def() { return &evd_track; }
};

#endif
