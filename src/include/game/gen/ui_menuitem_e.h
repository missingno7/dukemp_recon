// ui_menuitem: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_MENUITEM_E_H
#define GAME_UI_MENUITEM_E_H
#include "game/gen/ui_view_e.h"
#include "p3/p3_pml.h"

class ui_menuitem_e : public ui_view_e {	// size 0x2a0
public:
	dstring_t text;	// 0x1e4
	dstring_t n_pml;	// 0x1e8
	dstring_t s_pml;	// 0x1ec
	dstring_t d_pml;	// 0x1f0
	dstring_t commands[16];	// 0x1f4
	unsigned char text_flags;	// 0x234
	unsigned char n_pml_flags;	// 0x235
	unsigned char s_pml_flags;	// 0x236
	unsigned char d_pml_flags;	// 0x237
	int commands_count;	// 0x238
	bool field_23c;	// 0x23c
	bool cached[3];	// 0x23d
	pml_buffer_t buffers[3];	// 0x240
	ui_menuitem_e();
	virtual ~ui_menuitem_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_commands; }
	virtual const char *get_classname() { return "ui_menuitem"; }
	virtual void handler();
	virtual void vf_70();
	virtual bool vf_72(const char *a1);
	virtual void vf_78(ui_event_t *event);
	virtual void vf_83(int flags);
	virtual void vf_84(int index, const char *command);	// slot 84
	virtual void vf_85();	// slot 85
	static evalue_def_t evd_n_pml, evd_s_pml, evd_d_pml, evd_text, evd_commands;
	static evalue_def_t *last_evalue_def() { return &evd_commands; }
};

#endif
