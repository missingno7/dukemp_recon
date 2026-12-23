// dist_fog: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_DIST_FOG_E_H
#define GAME_DIST_FOG_E_H
#include "game/game.h"

class dist_fog_e : public area_e {	// size 0xaa0
public:
	unsigned long fog_color;	// 0xa88
	int field_a8c;	// 0xa8c
	vec3_t color;	// 0xa90
	float density;	// 0xa9c
	dist_fog_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_density; }
	virtual const char *get_classname() { return "dist_fog"; }
	virtual const char *get_default_name() { return "dist_fog"; }
	virtual void handler();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual unsigned long inside_color(float);
	static evalue_def_t evd_color, evd_density;
	static evalue_def_t *last_evalue_def() { return &evd_density; }
};

#endif
