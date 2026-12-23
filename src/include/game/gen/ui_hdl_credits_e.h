// ui_hdl_credits: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_CREDITS_E_H
#define GAME_UI_HDL_CREDITS_E_H
#include "game/gen/ui_handler_default_e.h"

class credits_e;
class ui_hdl_credits_e : public ui_handler_default_e {	// size 0x5f0
public:
	rect_t field_1d4;	// 0x1d4: place of the text at the start
	float time;	// 0x1e4: names ours
	int last_line;	// 0x1e8
	dstring_t lines[256];	// 0x1ec
	credits_e *credits;	// 0x5ec
	ui_hdl_credits_e();
	virtual ~ui_hdl_credits_e();
	virtual const char *get_classname() { return "ui_hdl_credits"; }
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
	virtual void vf_71();
	void sub_9f680();
	float sub_9f6f0();
};

#endif
