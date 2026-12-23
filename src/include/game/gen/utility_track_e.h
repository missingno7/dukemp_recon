// utility_track: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UTILITY_TRACK_E_H
#define GAME_UTILITY_TRACK_E_H
#include "game/game.h"

extern const char *classname_utility_track;

class utility_track_e : public object_e {	// size 0xe4c
public:
	vec3_t *route_point;	// 0xa14
	int route_point_count;	// 0xa18
	vec3_t *route_dir;	// 0xa1c
	int route_dir_count;	// 0xa20
	vec3_t *route_orient;	// 0xa24
	int route_orient_count;	// 0xa28
	float *route_speed;	// 0xa2c
	int route_speed_count;	// 0xa30
	bool draw_loop;	// 0xa34
	char end_link_name[1024];	// 0xa35
	quat_t *orient;	// 0xe38: route_orient as quaternions, name ours
	float *route_length;	// 0xe3c: length of each section, name ours
	vec3_t **curve_points;	// 0xe40: 129 points of each section, name ours
	float **curve_lengths;	// 0xe44: 128 distances between them, name ours
	utility_track_e *next_track;	// 0xe48
	utility_track_e();
	virtual ~utility_track_e();
	bool sub_b7c90(object_e *object, int *point, float *time, int *step, int flags, float *distance, vec3_t *direction);
	void sub_b8240(object_e *object, int from, int to, int step, int flags, float t, vec3_t *direction);	// orients the object
	virtual evalue_def_t *get_evalue_root() { return &evd_end_link_name; }
	virtual const char *get_classname() { return classname_utility_track; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual void edit_init();
	virtual const char *get_default_name() { return classname_utility_track; }
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual float vf_94(int from, int to);	// slot 94: computes the points of a section, returns its length
	virtual float vf_95(int from, int to);	// slot 95: length of a section
	virtual float vf_96(int from, int to, int flags, float speed, float length);	// slot 96: time for a section
	static evalue_def_t evd_draw_loop, evd_route_point, evd_route_dir, evd_route_orient, evd_route_speed, evd_track, evd_end_link_name;
	static evalue_def_t *last_evalue_def() { return &evd_end_link_name; }
};

#endif
