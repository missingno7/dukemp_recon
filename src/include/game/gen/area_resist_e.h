// area_resist: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_RESIST_E_H
#define GAME_AREA_RESIST_E_H
#include "game/gen/class_139700.h"

class actor_player_e;
extern const char *classname_area_resist;

class area_resist_e : public class_139700 {	// size 0xb6c
public:
	pin_t multiplier;	// 0xaf4
	int resistance;	// 0xb5c
	int falloff_dist;	// 0xb60
	int ground_factor;	// 0xb64
	int air_factor;	// 0xb68
	area_resist_e();
	virtual ~area_resist_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_falloff_dist; }
	virtual const char *get_classname() { return classname_area_resist; }
	virtual const char *get_default_name() { return classname_area_resist; }
	virtual void vf_111(actor_player_e *player);
	static evalue_def_t evd_resistance, evd_ground_factor, evd_air_factor, evd_falloff_dist;
	static evalue_def_t *last_evalue_def() { return &evd_falloff_dist; }
};

#endif
