// ui_hdl_intro: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_INTRO_E_H
#define GAME_UI_HDL_INTRO_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_intro_e : public ui_handler_default_e {	// size 0x11e0
public:
	dstring_t lines[32][32];	// 0x1d4: 32 pages of 32 lines, names ours
	int field_11d4;	// 0x11d4
	int page;	// 0x11d8
	float fade;	// 0x11dc
	ui_hdl_intro_e();
	virtual ~ui_hdl_intro_e();
	virtual void handler();
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
	virtual void vf_71();
	void sub_a2c20();
};

#endif
