// ui_hdl_delete_game: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_DELETE_GAME_E_H
#define GAME_UI_HDL_DELETE_GAME_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_delete_game_e : public ui_handler_default_e {	// size 0x1d4
public:
	ui_hdl_delete_game_e();
	virtual ~ui_hdl_delete_game_e();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_70();
	virtual void vf_71();
	virtual bool vf_75();
	void sub_9f940();
	void sub_9f9d0();
};

#endif
