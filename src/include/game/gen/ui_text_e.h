// ui_text: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_TEXT_E_H
#define GAME_UI_TEXT_E_H
#include "game/gen/ui_view_e.h"
#include "p3/p3_pml.h"

class ui_text_e : public ui_view_e {	// size 0x20c
public:
	dstring_t text;	// 0x1e4
	unsigned char text_flags;	// 0x1e8
	bool cached[1];	// 0x1e9: buffer holds the rendered text
	pml_buffer_t buffer[1];	// 0x1ec
	ui_text_e();
	virtual ~ui_text_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_text; }
	virtual const char *get_classname() { return "ui_text"; }
	virtual void handler();
	virtual void init();
	virtual void vf_70();
	virtual void vf_83(int flags);
	static evalue_def_t evd_text;
	static evalue_def_t *last_evalue_def() { return &evd_text; }
};

#endif
