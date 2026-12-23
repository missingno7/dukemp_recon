// ui_hdl_black: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_BLACK_E_H
#define GAME_UI_HDL_BLACK_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_black_e : public ui_handler_default_e {	// size 0x1e0
public:
	float field_1d4;	// 0x1d4: how black the screen is
	float field_1d8;	// 0x1d8: value of the frame before
	float field_1dc;	// 0x1dc
	ui_hdl_black_e();
	virtual ~ui_hdl_black_e();
	virtual void handler();
	virtual void vf_70();
	void sub_9eae0(float amount, bool show2, bool show3);
	float sub_9ed30();
};

#endif
