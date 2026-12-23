// ui_historyline: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HISTORYLINE_E_H
#define GAME_UI_HISTORYLINE_E_H
#include "game/gen/ui_inputline_e.h"

class ui_view_e;
class ui_historyline_e : public ui_inputline_e {	// size 0x1c68
public:
	char lines[25][256];	// 0x358
	unsigned int next_line;	// 0x1c58
	unsigned int line_count;	// 0x1c5c
	unsigned int browse_line;	// 0x1c60
	char unk_1c64[4];
	ui_historyline_e();
	virtual const char *get_classname() { return "ui_historyline"; }
	virtual void vf_78(ui_event_t *event);
	virtual bool vf_80(ui_view_e *view, int message, void *a3, void *a4);
	void add_line(const char *s);	// 0x119300, names of the helpers are ours
	const char *previous_line();	// 0x119360
	const char *following_line();	// 0x119390
};

#endif
