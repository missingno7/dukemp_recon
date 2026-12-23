// map_change: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MAP_CHANGE_E_H
#define GAME_MAP_CHANGE_E_H
#include "game/gen/area_waypoint_e.h"

class actor_player_e;
extern const char *classname_map_change;

class map_change_e : public area_waypoint_e {	// size 0xc6c
public:
	char target_map[64];	// 0xb5c
	char target_dest[64];	// 0xb9c
	int change_type;	// 0xbdc
	int fade_style;	// 0xbe0
	bool loading_message;	// 0xbe4
	pin_t force_change;	// 0xbe8
	int field_c50;	// 0xc50
	entity_proc_t *field_c54;	// 0xc54
	bool field_c58;	// 0xc58
	actor_player_e *field_c5c;	// 0xc5c
	int field_c60;	// 0xc60
	float field_c64;	// 0xc64
	int field_c68;	// 0xc68
	map_change_e();
	virtual ~map_change_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_loading_message; }
	virtual const char *get_classname() { return classname_map_change; }
	virtual const char *get_default_name() { return classname_map_change; }
	virtual void handler();
	virtual void init();
	virtual void net_recv_update(bool);
	virtual void vf_111(actor_player_e *player);
	void sub_9ad00();
	static evalue_def_t evd_rotation, evd_target_map, evd_target_dest, evd_change_type, evd_fade_style, evd_loading_message;
	static evalue_def_t *last_evalue_def() { return &evd_loading_message; }
};

#endif
