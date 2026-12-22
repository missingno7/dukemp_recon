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
	bool field_1ed;	// 0x1ed
	pml_buffer_t pml[1];	// 0x1f0
	bool was_active;	// 0x210: field_1d0 of the frame before, name ours
	ui_button_group_e();
	virtual ~ui_button_group_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_text; }
	virtual const char *get_classname() { return "ui_button_group"; }
	virtual void handler();
	virtual void init();
	virtual void vf_70();
	virtual bool vf_80(ui_view_e *view, int message, void *a3, void *a4);
	virtual void vf_83(char flags);
	entity_base_t *sub_114230(int a1);
	entity_base_t *sub_114270();
	static evalue_def_t evd_text;
	static evalue_def_t *last_evalue_def() { return &evd_text; }
};

#endif
