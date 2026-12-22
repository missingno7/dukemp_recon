// ui_model: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_MODEL_E_H
#define GAME_UI_MODEL_E_H
#include "game/gen/ui_view_e.h"

class ui_model_e : public ui_view_e {	// size 0x2a4
public:
	skmod_model_t *field_1e4;	// 0x1e4
	char model[64];	// 0x1e8
	char shader[64];	// 0x228
	vec3_t parent_position;	// 0x268
	vec3_t parent_rotation;	// 0x274
	vec3_t position;	// 0x280
	vec3_t rotation;	// 0x28c
	vec3_t scale;	// 0x298
	ui_model_e();
	virtual ~ui_model_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_model; }
	virtual void init();
	virtual void destroy();
	virtual void vf_70();
	static evalue_def_t evd_rotation, evd_scale, evd_position, evd_parent_position, evd_parent_rotation, evd_shader, evd_model;
	static evalue_def_t *last_evalue_def() { return &evd_model; }
};

#endif
