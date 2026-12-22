// area_force: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_FORCE_E_H
#define GAME_AREA_FORCE_E_H
#include "game/gen/class_1379c8.h"

extern const char *classname_area_force;

class area_force_e : public class_1379c8 {	// size 0xb78
public:
	pin_t multiplier;	// 0xaf4
	int force_type;	// 0xb5c
	int power;	// 0xb60
	int falloff_dist;	// 0xb64
	int ground_factor;	// 0xb68
	int air_factor;	// 0xb6c
	bool affect_player;	// 0xb70
	bool affect_monsters;	// 0xb71
	bool affect_particles;	// 0xb72
	bool affect_debris;	// 0xb73
	bool affect_decals;	// 0xb74
	area_force_e();
	virtual ~area_force_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_falloff_dist; }
	virtual const char *get_classname() { return classname_area_force; }
	virtual const char *get_default_name() { return classname_area_force; }
	virtual void handler();
	static evalue_def_t evd_direction, evd_power, evd_force_type, evd_ground_factor, evd_air_factor, evd_affect_player, evd_affect_monsters, evd_affect_particles, evd_affect_debris, evd_affect_decals, evd_falloff_dist;
	static evalue_def_t *last_evalue_def() { return &evd_falloff_dist; }
};

#endif
