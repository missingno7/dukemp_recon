// ui_hdl_msgbox: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_MSGBOX_E_H
#define GAME_UI_HDL_MSGBOX_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_msgbox_e : public ui_handler_default_e {	// size 0x1d8
public:
	bool field_1d4;	// 0x1d4
	ui_hdl_msgbox_e();
	virtual ~ui_hdl_msgbox_e();
	virtual bool vf_64(int a1, int a2, int a3, int a4);
	virtual bool vf_65(int a1, int a2, int a3, int a4);
	virtual void vf_70();
	virtual void vf_71();
	virtual bool vf_75();
	void sub_a4b40();
	void sub_a4b70();
};

#endif
