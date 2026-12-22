// obstacle_mgr: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_OBSTACLE_MGR_E_H
#define GAME_OBSTACLE_MGR_E_H
#include "game/game.h"

extern const char *classname_obstacle_mgr;

class obstacle_mgr_e : public object_e {	// size 0xef0
public:
	float interval_min;	// 0xa14
	float interval_max;	// 0xa18
	bool use_next_track;	// 0xa1c
	bool use_track_speed;	// 0xa1d
	bool use_track_orient;	// 0xa1e
	char track_name[1024];	// 0xa1f
	pin_t force;	// 0xe20
	entity_t *field_e88;	// 0xe88
	int field_e8c;	// 0xe8c
	int field_e90;	// 0xe90
	int field_e94;	// 0xe94
	int field_e98;	// 0xe98
	char unk_e9c[8];
	int field_ea4;	// 0xea4
	bmem_manager field_ea8;	// 0xea8
	int field_ebc;	// 0xebc
	int field_ec0;	// 0xec0
	char unk_ec4[8];
	int field_ecc;	// 0xecc
	bmem_manager field_ed0;	// 0xed0
	int field_ee4;	// 0xee4
	bool field_ee8;	// 0xee8
	int field_eec;	// 0xeec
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
	virtual void vf_94(int a1);	// slot 94
	static evalue_def_t evd_interval_min, evd_interval_max, evd_use_next_track, evd_use_track_speed, evd_use_track_orient, evd_track_name;
	static evalue_def_t *last_evalue_def() { return &evd_track_name; }
};

#endif
