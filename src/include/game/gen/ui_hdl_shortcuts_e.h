// ui_hdl_shortcuts: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_SHORTCUTS_E_H
#define GAME_UI_HDL_SHORTCUTS_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_shortcuts_e : public ui_handler_default_e {	// size 0x1d4
public:
	ui_hdl_shortcuts_e();
	virtual ~ui_hdl_shortcuts_e();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual void vf_68();
};

#endif
