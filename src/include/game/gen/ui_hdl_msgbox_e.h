// ui_hdl_msgbox: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_MSGBOX_E_H
#define GAME_UI_HDL_MSGBOX_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_msgbox_e : public ui_handler_default_e {	// size 0x1d8
public:
	bool accepted;	// 0x1d4, name ours
	ui_hdl_msgbox_e();
	virtual ~ui_hdl_msgbox_e();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_70();
	virtual void vf_71();
	virtual bool vf_75();
	void sub_a4b40();
	void sub_a4b70();
};

#endif
