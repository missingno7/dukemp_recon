// area_ice: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_ICE_E_H
#define GAME_AREA_ICE_E_H
#include "game/gen/class_139700.h"

class actor_player_e;
extern const char *classname_area_ice;

class area_ice_e : public class_139700 {	// size 0xb64
public:
	pin_t multiplier;	// 0xaf4
	int icyness;	// 0xb5c
	int falloff_dist;	// 0xb60
	area_ice_e();
	virtual ~area_ice_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_falloff_dist; }
	virtual const char *get_classname() { return classname_area_ice; }
	virtual const char *get_default_name() { return classname_area_ice; }
	virtual void vf_111(actor_player_e *player);
	static evalue_def_t evd_icyness, evd_falloff_dist;
	static evalue_def_t *last_evalue_def() { return &evd_falloff_dist; }
};

#endif
