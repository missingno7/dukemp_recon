// ui_logview: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_LOGVIEW_E_H
#define GAME_UI_LOGVIEW_E_H
#include "p3/p3_pml.h"
#include "game/gen/ui_view_e.h"

class ui_logview_e : public ui_view_e {	// size 0x22c
public:
	int offset;	// 0x1e4
	pml_buffer_t buffer;	// 0x1e8
	pml_buffer_t line_buffer;	// 0x208
	float refresh_time;	// 0x228
	ui_logview_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_offset; }
	virtual const char *get_classname() { return "ui_logview"; }
	virtual void vf_70();
	static evalue_def_t evd_offset;
	static evalue_def_t *last_evalue_def() { return &evd_offset; }
};

#endif
