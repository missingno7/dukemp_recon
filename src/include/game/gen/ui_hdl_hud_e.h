// ui_hdl_hud: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_HUD_E_H
#define GAME_UI_HDL_HUD_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_hud_e : public ui_handler_default_e {	// size 0x1968
public:
	char unk_1d4[6036];
	ui_hdl_hud_e();
	virtual ~ui_hdl_hud_e();
	virtual void handler();
	virtual void vf_68();
	virtual void vf_70();
};

#endif
