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
	int *step_count;	// 0xb28: steps of each segment, name ours
	vec4_t *curve;	// 0xb2c: points of the curve, w is the distance from the start, name ours
	unsigned int stride;	// 0xb30: points of a segment in curve, name ours
	bool ready;	// 0xb34, name ours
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
	virtual void vf_113(class_137378 *object, vec3_t *move);
	virtual bool vf_114(class_137378 *object, vec3_t *angles);
	virtual int vf_115(class_137378 *object);
	virtual void vf_116(class_137378 *object);
	virtual void vf_117(vec3_t *offset, class_137378 *object);
	virtual void vf_118(vec3_t *offset, const vec3_t &position);
	virtual void vf_119(class_137378 *object, camera_shot_t *shot);
	virtual void vf_120(class_137378 *object, const vec3_t &position);
	virtual bool vf_121(class_137378 *object);
	virtual bool vf_122(class_137378 *object, float *a2, float *a3, bool *a4);
	virtual void vf_123(vec3_t *position);
	virtual void vf_124(vec3_t *offset, const vec3_t &position, int segment, int step);	// slot 124
	virtual void vf_125(vec3_t *out, const vec3_t &position, int segment, int step);	// slot 125
	// Names of the following functions are ours. A segment is -1 before the start, -2 after the end, -3 unknown.
	void build_curve();
	void get_side_dir(vec3_t *dir, int from, int to);
	void get_plane(const vec3_t &a, const vec3_t &b, vec4_t *plane);
	bool find_step(const vec3_t &pos, int segment, int *step);
	bool on_step(const vec3_t &pos, int segment, int step);
	int get_steps(int segment);
	bool is_beside(const vec3_t &pos, const vec3_t &a, const vec3_t &b);
	int find_segment(class_137378 *object, int *step);
	void find_nearest(const vec3_t &pos, int segment, float *best, int *best_segment, int *best_step);
	bool get_line(int segment, int step, vec3_t *a, vec3_t *b);
	bool get_add_line(int segment, vec3_t *a, vec3_t *b);
	void adjust_offset(class_137378 *object, vec3_t *offset, int segment, int step, int *new_segment, int *new_step);
	void turn_along(const vec4_t &plane, class_137378 *object);
	static evalue_def_t evd_route_point, evd_route_dir, evd_camera_offset, evd_no_offset, evd_add_offset, evd_sync_cameras, evd_looped, evd_track;
	static evalue_def_t *last_evalue_def() { return &evd_track; }
};

#endif
