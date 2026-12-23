// ui_input_alphanum: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_INPUT_ALPHANUM_E_H
#define GAME_UI_INPUT_ALPHANUM_E_H
#include "game/gen/ui_inputline_e.h"

class ui_input_alphanum_e : public ui_inputline_e {	// size 0x358
public:
	virtual const char *get_classname() { return "ui_input_alphanum"; }
	virtual void vf_78(ui_event_t *event);
};

#endif
