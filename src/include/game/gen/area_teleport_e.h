// area_teleport: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_TELEPORT_E_H
#define GAME_AREA_TELEPORT_E_H
#include "game/gen/area_waypoint_e.h"

class actor_player_e;
extern const char *classname_area_teleport;

class area_teleport_e : public area_waypoint_e {	// size 0xd74
public:
	char unk_b5c[416];
	char target[32];	// 0xcfc
	bool start_on;	// 0xd1c
	int effect_type;	// 0xd20
	int fade_style;	// 0xd24
	float delay;	// 0xd28
	char unk_d2c[72];
	area_teleport_e();
	virtual ~area_teleport_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_delay; }
	virtual const char *get_classname() { return classname_area_teleport; }
	virtual const char *get_default_name() { return classname_area_teleport; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_111(actor_player_e *a1);
	void sub_9d890();
	static evalue_def_t evd_rotation, evd_target, evd_start_on, evd_effect_type, evd_fade_style, evd_delay;
	static evalue_def_t *last_evalue_def() { return &evd_delay; }
};

#endif
