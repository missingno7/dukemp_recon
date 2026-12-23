// area_waypoint: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_WAYPOINT_E_H
#define GAME_AREA_WAYPOINT_E_H
#include "game/gen/class_138a88.h"

class actor_player_e;
extern const char *classname_area_waypoint;

class area_waypoint_e : public class_138a88 {	// size 0xb5c
public:
	pin_t tripped;	// 0xaf4
	area_waypoint_e();
	virtual ~area_waypoint_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_rotation; }
	virtual const char *get_classname() { return classname_area_waypoint; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_area_waypoint; }
	virtual void vf_111(actor_player_e *player);
	virtual void vf_113(actor_player_e *player, area_waypoint_e *destination, bool save);	// slot 113
	static evalue_def_t evd_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_rotation; }
};

#endif
