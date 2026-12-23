// ui_button_group: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_BUTTON_GROUP_E_H
#define GAME_UI_BUTTON_GROUP_E_H
#include "p3/p3_pml.h"
#include "game/gen/ui_group_e.h"

class ui_view_e;
class ui_button_group_e : public ui_group_e {	// size 0x214
public:
	dstring_t text;	// 0x1e8
	unsigned char text_flags;	// 0x1ec
	bool cached[1];	// 0x1ed: one for each pml, as in ui_text_e; the constructor clears it in a loop
	pml_buffer_t pml[1];	// 0x1f0
	bool was_active;	// 0x210: field_1d0 of the frame before, name ours
	ui_button_group_e();
	virtual ~ui_button_group_e();
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname();
	virtual void handler();
	virtual void init();
	virtual void vf_70();
	virtual bool vf_80(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_83(int flags);
	static evalue_def_t evd_text;
	static evalue_def_t *last_evalue_def() { return &evd_text; }
};

#endif
