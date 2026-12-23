// ui_hdl_newgame: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_NEWGAME_E_H
#define GAME_UI_HDL_NEWGAME_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_newgame_e : public ui_handler_default_e {	// size 0x1d8
public:
	bool accepted;	// 0x1d4, name ours
	ui_hdl_newgame_e();
	virtual ~ui_hdl_newgame_e();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_70();
	virtual void vf_71();
	void sub_a4f70();	// close
	void start_game();	// 0xa4e80
};

#endif
