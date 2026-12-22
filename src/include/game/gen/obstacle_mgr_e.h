// obstacle_mgr: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_OBSTACLE_MGR_E_H
#define GAME_OBSTACLE_MGR_E_H
#include "game/game.h"

extern const char *classname_obstacle_mgr;

class utility_track_e;

class obstacle_mgr_e : public object_e {	// size 0xef0
public:
	float interval_min;	// 0xa14
	float interval_max;	// 0xa18
	bool use_next_track;	// 0xa1c
	bool use_track_speed;	// 0xa1d
	bool use_track_orient;	// 0xa1e
	char track_name[1024];	// 0xa1f
	pin_t force;	// 0xe20
	utility_track_e *track;	// 0xe88
	float last_time;	// 0xe8c
	entity_t *field_e90;	// 0xe90
	vptrlist_t moving;	// 0xe94: obstacles on the track
	bmem_manager moving_mm;	// 0xea8
	vptrlist_t obstacles;	// 0xebc: they wait for their turn
	bmem_manager obstacles_mm;	// 0xed0
	float interval;	// 0xee4
	bool random_interval;	// 0xee8
	int track_flags;	// 0xeec
	obstacle_mgr_e();
	virtual ~obstacle_mgr_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_track_name; }
	virtual const char *get_classname() { return classname_obstacle_mgr; }
	virtual const char *get_default_name() { return classname_obstacle_mgr; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_94(object_e *obstacle);	// slot 94
	static evalue_def_t evd_interval_min, evd_interval_max, evd_use_next_track, evd_use_track_speed, evd_use_track_orient, evd_track_name;
	static evalue_def_t *last_evalue_def() { return &evd_track_name; }
};

#endif
