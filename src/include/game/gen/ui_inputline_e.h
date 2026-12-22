// ui_inputline: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_INPUTLINE_E_H
#define GAME_UI_INPUTLINE_E_H
#include "game/gen/ui_view_e.h"

class ui_inputline_e : public ui_view_e {	// size 0x358
public:
	dstring_t style;	// 0x1e4
	dstring_t prompt;	// 0x1e8
	dstring_t cursor;	// 0x1ec
	int limit;	// 0x1f0
	bool keep_input;	// 0x1f4
	char input[259];	// 0x1f5: name ours
	int field_2f8;	// 0x2f8
	char unk_2fc[92];
	ui_inputline_e();
	void clear();	// 0x117410, name ours
	const char *get_text();	// 0x117480, name ours
	virtual evalue_def_t *get_evalue_root() { return &evd_keep_input; }
	virtual const char *get_classname() { return "ui_inputline"; }
	virtual void handler();
	virtual void init();
	virtual void vf_70();
	virtual void vf_78(int a1);
	static evalue_def_t evd_style, evd_prompt, evd_cursor, evd_limit, evd_keep_input;
	static evalue_def_t *last_evalue_def() { return &evd_keep_input; }
};

#endif
