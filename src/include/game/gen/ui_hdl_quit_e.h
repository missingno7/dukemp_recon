// ui_hdl_quit: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_QUIT_E_H
#define GAME_UI_HDL_QUIT_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_quit_e : public ui_handler_default_e {	// size 0x1d4
public:
	ui_hdl_quit_e();
	virtual ~ui_hdl_quit_e();
	virtual void handler();
	virtual bool vf_64(int a1, int a2, int a3, int a4);
	virtual bool vf_65(int a1, int a2, int a3, int a4);
	virtual void vf_70();
	virtual bool vf_75();
};

#endif
