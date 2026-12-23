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
	ui_view_e *field_210;	// 0x210
	int field_214;	// 0x214
	int field_218;	// 0x218
	ui_handler_e *handler_entity;	// 0x21c
	float field_220;	// 0x220
	float field_224;	// 0x224
	int field_228;	// 0x228
	int field_22c;	// 0x22c
	char unk_230[4];
	int field_234;	// 0x234
	int field_238;	// 0x238
	ui_window_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_wclass; }
	virtual const char *get_classname() { return "ui_window"; }
	virtual void sig_system();
	virtual void init();
	virtual void post_init();
	virtual void vf_70();
	virtual void vf_73(float a1, float a2, bool a3);
	virtual bool vf_77(bool on);
	virtual void vf_78(int a1);
	virtual bool vf_80(ui_view_e *view, int message, void *a3, void *a4);
	virtual int vf_81(int a1);
	virtual int vf_82(int a1);
	virtual void vf_88(float a1, float a2);	// slot 88
	virtual void vf_89(int a1);	// slot 89
	virtual void vf_90(int a1);	// slot 90
	virtual void vf_91(int a1);	// slot 91
	virtual void vf_92();	// slot 92
	void set_handler(const char *cls);	// name ours
	void sub_115c10(ui_window_e *a1);
	void sub_1160b0(int a1);
	void sub_1161e0(int a1);
	void set_focus(ui_view_e *view);	// 0x1163b0, name ours
	static evalue_def_t evd_wclass;
	static evalue_def_t *last_evalue_def() { return &evd_wclass; }
};

#endif
