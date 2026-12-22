// ui_hdl_options_graphics: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_OPTIONS_GRAPHICS_E_H
#define GAME_UI_HDL_OPTIONS_GRAPHICS_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_options_graphics_e : public ui_handler_default_e {	// size 0x208
public:
	int field_1d4;	// 0x1d4
	int field_1d8;	// 0x1d8
	char unk_1dc[20];
	int field_1f0;	// 0x1f0
	int field_1f4;	// 0x1f4
	char unk_1f8[8];
	int field_200;	// 0x200
	int field_204;	// 0x204
	ui_hdl_options_graphics_e();
	virtual ~ui_hdl_options_graphics_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *a3, void *a4);
	virtual void vf_70();
	void sub_a77f0();
	void sub_a8130();
	void sub_a8c70();
	void sub_a8cd0();
};

#endif
