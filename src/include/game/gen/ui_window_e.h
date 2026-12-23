// ui_window: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_WINDOW_E_H
#define GAME_UI_WINDOW_E_H
#include "game/gen/ui_group_e.h"

class ui_view_e;
class ui_handler_e;

class ui_window_e : public ui_group_e {	// size 0x23c
public:
	char wclass[32];	// 0x1e8
	int field_208;	// 0x208
	bool field_20c;	// 0x20c
	bool field_20d;	// 0x20d
	ui_view_e *selected_view;	// 0x210
	ui_view_e *key_view;	// 0x214
	ui_view_e *mouse_view;	// 0x218
	ui_handler_e *handler_entity;	// 0x21c
	float field_220;	// 0x220
	float field_224;	// 0x224
	vptrlist_t tabs;	// 0x228: views with a tab number, in their order
	ui_window_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_wclass; }
	virtual const char *get_classname() { return "ui_window"; }
	virtual void sig_system();
	virtual void init();
	virtual void post_init();
	virtual void vf_70();
	virtual void vf_73(float a1, float a2, bool a3);
	virtual bool vf_77(bool on);
	virtual void vf_78(ui_event_t *event);
	virtual bool vf_80(ui_view_e *view, int message, void *a3, void *a4);
	virtual ui_view_e *vf_81(ui_view_e *view);
	virtual ui_view_e *vf_82(ui_view_e *view);
	virtual void vf_88(float a1, float a2);	// slot 88
	virtual void set_selected_view(ui_view_e *view);	// slot 89
	virtual void set_key_view(ui_view_e *view);	// slot 90
	virtual void set_mouse_view(ui_view_e *view);	// slot 91
	virtual void clear_mouse_view();	// slot 92
	void enter_group(ui_group_e *group);
	void set_handler(const char *source);	// 0x1160b0
	void add_tab(ui_view_e *view);	// 0x1162b0
	void remove_tab(ui_view_e *view);
	void collect_tabs(ui_group_e *group);
	void set_focus(ui_view_e *view);	// 0x1163b0, name ours
	static evalue_def_t evd_wclass;
	static evalue_def_t *last_evalue_def() { return &evd_wclass; }
};

#endif
