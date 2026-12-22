// ui_hdl_credits: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_CREDITS_E_H
#define GAME_UI_HDL_CREDITS_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_credits_e : public ui_handler_default_e {	// size 0x5f0
public:
	char unk_1d4[1052];
	ui_hdl_credits_e();
	virtual ~ui_hdl_credits_e();
	virtual const char *get_classname() { return "ui_hdl_credits"; }
	virtual void handler();
	virtual bool vf_64(int id, int message, void *a3, void *a4);
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
	virtual void vf_71();
};

#endif
