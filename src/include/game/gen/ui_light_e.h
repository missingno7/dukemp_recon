// ui_light: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_LIGHT_E_H
#define GAME_UI_LIGHT_E_H
#include "game/gen/ui_view_e.h"

class ui_light_e : public ui_view_e {	// size 0x204
public:
	light_e *light;	// 0x1e4, name ours
	vec3_t position;	// 0x1e8
	vec3_t color;	// 0x1f4
	float distance;	// 0x200
	ui_light_e();
	virtual ~ui_light_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_distance; }
	virtual void init();
	virtual void vf_70();
	static evalue_def_t evd_position, evd_color, evd_distance;
	static evalue_def_t *last_evalue_def() { return &evd_distance; }
};

#endif
