// hdl_console: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_HDL_CONSOLE_E_H
#define GAME_HDL_CONSOLE_E_H
#include "game/gen/ui_handler_default_e.h"

class hdl_console_e : public ui_handler_default_e {	// size 0x1e0
public:
	float scroll_time;	// 0x1d4: names ours
	int scroll_lines;	// 0x1d8
	bool scrolling;	// 0x1dc
	hdl_console_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual void vf_68();
	virtual void vf_70();
	virtual void vf_71();
};

#endif
