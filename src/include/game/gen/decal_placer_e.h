// decal_placer: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_DECAL_PLACER_E_H
#define GAME_DECAL_PLACER_E_H
#include "game/game.h"

class decal_placer_e : public object_e {	// size 0xa74
public:
	vec3_t project_direction;	// 0xa14
	vec3_t fluctuation;	// 0xa20
	int rand_seed;	// 0xa2c
	int decal_count;	// 0xa30
	char decal_script[64];	// 0xa34
	decal_placer_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_decal_script; }
	virtual const char *get_classname() { return "decal_placer"; }
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual const char *get_default_name() { return "decal_placer"; }
	virtual void init();
	static evalue_def_t evd_project_direction, evd_fluctuation, evd_rand_seed, evd_decal_count, evd_decal_script;
	static evalue_def_t *last_evalue_def() { return &evd_decal_script; }
};

#endif
