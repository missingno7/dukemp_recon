// ui_hdl_options_controls: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_OPTIONS_CONTROLS_E_H
#define GAME_UI_HDL_OPTIONS_CONTROLS_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_options_controls_e : public ui_handler_default_e {	// size 0x6290
public:
	char unk_1d4[24736];
	int field_6274;	// 0x6274
	int field_6278;	// 0x6278
	int field_627c;	// 0x627c
	int field_6280;	// 0x6280
	int field_6284;	// 0x6284
	int field_6288;	// 0x6288
	char unk_628c[4];
	ui_hdl_options_controls_e();
	virtual ~ui_hdl_options_controls_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *a3, void *a4);
	virtual bool vf_65(ui_view_e *view, int message, void *a3, void *a4);
	virtual void vf_70();
	void sub_a62f0();
	void sub_a6890(int a1);
};

#endif
