// ui_historyline: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HISTORYLINE_E_H
#define GAME_UI_HISTORYLINE_E_H
#include "game/gen/ui_inputline_e.h"

class ui_historyline_e : public ui_inputline_e {	// size 0x1c68
public:
	char unk_358[6400];
	int field_1c58;	// 0x1c58
	int field_1c5c;	// 0x1c5c
	char unk_1c60[8];
	ui_historyline_e();
	virtual const char *get_classname() { return "ui_historyline"; }
	virtual void vf_78(int a1);
	virtual bool vf_80(int a1, int a2, int a3, int a4);
	void sub_119300(bool *a1);
};

#endif
