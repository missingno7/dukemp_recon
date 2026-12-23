// ui_hdl_help: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_HELP_E_H
#define GAME_UI_HDL_HELP_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_help_e : public ui_handler_default_e {	// size 0x4f8
public:
	dstring_t texts[200];	// 0x1d4: names ours
	int page;	// 0x4f4
	ui_hdl_help_e();
	virtual ~ui_hdl_help_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_68();
	virtual void vf_70();
	void sub_a0c60(int a1);
	const char *sub_a0da0(const char *device, const char *impulse);
	void sub_a0eb0(int step, bool sound);
};

#endif
