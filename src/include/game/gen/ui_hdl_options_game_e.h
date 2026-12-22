// ui_hdl_options_game: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_OPTIONS_GAME_E_H
#define GAME_UI_HDL_OPTIONS_GAME_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_options_game_e : public ui_handler_default_e {	// size 0x1f4
public:
	char unk_1d4[32];
	ui_hdl_options_game_e();
	virtual ~ui_hdl_options_game_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *a3, void *a4);
	virtual void vf_70();
};

#endif
