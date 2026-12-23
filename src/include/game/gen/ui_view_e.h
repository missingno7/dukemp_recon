// ui_view: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_VIEW_E_H
#define GAME_UI_VIEW_E_H
#include "game/game.h"

class ui_window_e;
class ui_view_e : public entity_t {	// size 0x1e4
public:
	rect_t csystem;	// 0xe4
	rect_t coords;	// 0xf4
	rect_t area;	// 0x104
	int tab;	// 0x114
	bool dynamic_csystem;	// 0x118
	char tooltip[128];	// 0x119
	unsigned char csystem_flags;	// 0x199
	unsigned char coords_flags;	// 0x19a
	unsigned char area_flags;	// 0x19b
	unsigned char tab_flags;	// 0x19c
	ui_window_e *window;	// 0x1a0: name ours
	int id;	// 0x1a4
	int field_1a8;	// 0x1a8
	bool field_1ac;	// 0x1ac
	rect_t field_1b0;	// 0x1b0: bounds of the text
	float field_1c0;	// 0x1c0
	float field_1c4;	// 0x1c4
	float field_1c8;	// 0x1c8
	float field_1cc;	// 0x1cc
	bool field_1d0;	// 0x1d0
	bool field_1d1;	// 0x1d1
	bool field_1d2;	// 0x1d2
	int field_1d4;	// 0x1d4
	int field_1d8;	// 0x1d8
	int field_1dc;	// 0x1dc
	bool field_1e0;	// 0x1e0
	bool field_1e1;	// 0x1e1
	bool field_1e2;	// 0x1e2
	bool field_1e3;	// 0x1e3
	ui_view_e();
	virtual ~ui_view_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_tab; }
	virtual const char *get_classname() { return "ui_view"; }
	virtual void handler();
	virtual void init();
	virtual void vf_64(int a1);	// slot 64
	virtual void vf_65(int a1);	// slot 65
	virtual void vf_66(int a1, float a2, float a3);	// slot 66
	virtual void vf_67(int a1);	// slot 67
	virtual void vf_68(int a1);	// slot 68
	virtual void vf_69(int a1);	// slot 69
	virtual void vf_70();	// slot 70
	virtual void vf_71();	// slot 71
	virtual bool vf_72(const char *a1);	// slot 72
	virtual void vf_73(float a1, float a2, bool a3);	// slot 73
	virtual ui_view_e *vf_74(int a1);	// slot 74: the child with this id
	virtual void vf_75(int a1);	// slot 75
	virtual void vf_76();	// slot 76
	virtual bool vf_77(int a1);	// slot 77
	virtual void vf_78(int a1);	// slot 78
	virtual void vf_79(int a1);	// slot 79
	virtual bool vf_80(ui_view_e *view, int message, void *a3, void *a4);	// slot 80
	virtual int vf_81(int a1);	// slot 81
	virtual int vf_82(int a1);	// slot 82
	virtual void vf_83(char flags);	// slot 83
	bool is_enabled() const;	// 0x114e90, name ours
	bool is_visible() const;	// 0x114ea0: field_1e2, name ours
	bool is_active();	// field_1e1; name ours, after the letter in the window list of the program
	bool set_active(bool on);	// name ours
	bool set_input(bool on);	// field_1e0; name ours
	float from_x(float x);	// pixels to the coordinate system; names ours
	float from_y(float y);
	bool sub_114eb0();
	int sub_115170();
	int set_id(int new_id);	// 0x115180, returns the old one, name ours
	void sub_1151a0();
	bool sub_115670(int a1);
	bool sub_1156e0(int a1);
	float sub_115860(float a1);
	float sub_115880(float a1);
	static evalue_def_t evd_coords, evd_area, evd_csystem, evd_tooltip, evd_id, evd_dynamic_csystem, evd_tab;
	static evalue_def_t *last_evalue_def() { return &evd_tab; }
};

#endif
