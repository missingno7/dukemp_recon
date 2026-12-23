// ui_hdl_mainmenu: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_MAINMENU_E_H
#define GAME_UI_HDL_MAINMENU_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_mainmenu_e : public ui_handler_default_e {	// size 0x1d4
public:
	ui_hdl_mainmenu_e();
	virtual ~ui_hdl_mainmenu_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
	virtual void vf_71();
};

#endif
