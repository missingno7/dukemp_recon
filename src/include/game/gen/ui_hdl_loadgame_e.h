// ui_hdl_loadgame: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_LOADGAME_E_H
#define GAME_UI_HDL_LOADGAME_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_loadgame_e : public ui_handler_default_e {	// size 0x1e0
public:
	int field_1d4;	// 0x1d4
	int field_1d8;	// 0x1d8
	int field_1dc;	// 0x1dc
	ui_hdl_loadgame_e();
	virtual ~ui_hdl_loadgame_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *a3, void *a4);
	virtual bool vf_65(ui_view_e *view, int message, void *a3, void *a4);
	virtual void vf_69();
	virtual void vf_70();
	void sub_a32f0();
	void sub_a3640();
	void sub_a3ed0(int a1);
};

#endif
