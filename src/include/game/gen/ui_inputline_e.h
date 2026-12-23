// ui_inputline: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_INPUTLINE_E_H
#define GAME_UI_INPUTLINE_E_H
#include "game/gen/ui_view_e.h"
#include "game/ui_event.h"
#include "p3/p3_pml.h"

class ui_inputline_e : public ui_view_e {	// size 0x358
public:
	dstring_t style;	// 0x1e4
	dstring_t prompt;	// 0x1e8
	dstring_t cursor;	// 0x1ec
	int limit;	// 0x1f0
	bool keep_input;	// 0x1f4
	char input[256];	// 0x1f5
	bool blink;	// 0x2f5
	unsigned int cursor_pos;	// 0x2f8
	double blink_time;	// 0x300
	float blink_rate;	// 0x308
	double repeat_time;	// 0x310
	bool key_repeat;	// 0x318
	ui_event_t repeat_event;	// 0x31c
	pml_buffer_t buffer;	// 0x330
	bool insert_mode;	// 0x350
	ui_inputline_e();
	void clear();	// 0x117410, name ours
	const char *get_text();	// 0x117480, name ours
	virtual evalue_def_t *get_evalue_root() { return &evd_keep_input; }
	virtual const char *get_classname() { return "ui_inputline"; }
	virtual void handler();
	virtual void init();
	virtual void vf_70();
	virtual void vf_78(ui_event_t *event);
	void set_cursor(unsigned int pos, bool from_end);
	unsigned int get_cursor();
	void set_input(const char *s);
	void remove(unsigned int pos, unsigned int count);
	void insert(unsigned int pos, const char *s);
	static evalue_def_t evd_style, evd_prompt, evd_cursor, evd_limit, evd_keep_input;
	static evalue_def_t *last_evalue_def() { return &evd_keep_input; }
};

#endif
