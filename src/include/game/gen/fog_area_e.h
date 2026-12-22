// fog_area: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_FOG_AREA_E_H
#define GAME_FOG_AREA_E_H
#include "game/game.h"

class fog_area_e : public area_e {	// size 0xacc
public:
	float field_a88;	// 0xa88
	int field_a8c;	// 0xa8c
	unsigned long field_a90;	// 0xa90
	bsp_entry_t *field_a94;	// 0xa94
	float field_a98;	// 0xa98
	float field_a9c;	// 0xa9c
	float field_aa0;	// 0xaa0
	float field_aa4;	// 0xaa4
	float frequency;	// 0xaa8
	float amplitude;	// 0xaac
	float density;	// 0xab0
	vec4_t color;	// 0xab4
	float max_fog;	// 0xac4
	float field_ac8;	// 0xac8
	fog_area_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_max_fog; }
	virtual const char *get_classname() { return "fog_area"; }
	virtual const char *get_default_name() { return "fog_area"; }
	virtual void handler();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual float inside_dist(const vec3_t &, const vec3_t &);
	virtual float inside_intensity(float);
	virtual unsigned long inside_color(float);
	virtual void transform(matrix_t *);
	virtual float vf_110(int a1, int a2);	// slot 110
	virtual float vf_111(int a1, int a2);	// slot 111
	static evalue_def_t evd_color, evd_frequency, evd_amplitude, evd_density, evd_max_fog;
	static evalue_def_t *last_evalue_def() { return &evd_max_fog; }
};

#endif
