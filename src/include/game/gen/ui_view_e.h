// ui_view: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_VIEW_E_H
#define GAME_UI_VIEW_E_H
#include "game/game.h"

class ui_window_e;
class ui_view_e;

// Input for a view. Names ours.
struct ui_event_t;	// game/ui_event.h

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
	int select_mode;	// 0x1a8: 1 selected in the window, 2 has the keyboard, 4 stays selected without the mouse, 8 has the keyboard first
	bool append;	// 0x1ac: goes to the end of the group
	rect_t screen_coords;	// 0x1b0: -1 to 1
	rect_t screen_area;	// 0x1c0
	bool mouse_inside;	// 0x1d0
	bool mouse_entered;	// 0x1d1
	bool mouse_left;	// 0x1d2
	float mouse_x;	// 0x1d4
	float mouse_y;	// 0x1d8
	int mouse_buttons;	// 0x1dc
	bool selected;	// 0x1e0
	bool enabled;	// 0x1e1
	bool visible;	// 0x1e2
	bool area_set;	// 0x1e3: area is not a copy of coords
	ui_view_e();
	virtual ~ui_view_e();
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname();
	virtual void handler();
	virtual void init();
	virtual void to_csystem(rect_t *rect);	// slot 64
	virtual void to_screen(rect_t *rect);	// slot 65
	virtual void get_moved_coords(rect_t *rect, float x, float y);	// slot 66
	virtual void get_screen_coords(rect_t *rect);	// slot 67
	virtual void get_screen_area(rect_t *rect);	// slot 68
	virtual void get_coords(rect_t *rect);	// slot 69
	virtual void vf_70();	// slot 70
	virtual void vf_71();	// slot 71
	virtual bool vf_72(const char *command);	// slot 72
	virtual void vf_73(float dx, float dy, bool only_area);	// slot 73
	virtual ui_view_e *vf_74(int view_id);	// slot 74: the child with this id
	virtual ui_view_e *vf_75(const char *view_name);	// slot 75: the child with this name
	virtual void vf_76();	// slot 76
	virtual bool vf_77(bool on);	// slot 77
	virtual void vf_78(ui_event_t *event);	// slot 78
	virtual void vf_79(ui_event_t *event);	// slot 79
	virtual bool vf_80(ui_view_e *view, int message, void *data, void *extra);	// slot 80: an input message. data and extra point to the code and the flags of the key, to the position or the button of the mouse, or are 0; see handler vf_78
	virtual ui_view_e *vf_81(ui_view_e *view);	// slot 81: the next one in the order of the tabs
	virtual ui_view_e *vf_82(ui_view_e *view);	// slot 82: the one before
	virtual void vf_83(int what);	// slot 83: something has changed
	bool is_visible() const;	// 0x114ea0, name ours
	bool is_enabled() const;	// 0x114e90, name ours
	bool is_active();	// the same in the program; name ours, after the letter in its window list
	bool is_selected();
	int get_id();
	int set_id(int new_id);	// 0x115180, returns the old one, name ours
	void update_screen();
	bool set_active(bool on);	// 0x115670, name ours
	bool set_input(bool on);	// 0x1156e0: select; name ours
	float csystem_width(float width);
	float csystem_height(float height);
	float from_x(float x);	// 0x1158a0: units of the view to the screen; names ours
	float from_y(float y);	// 0x1158c0
	static evalue_def_t evd_coords, evd_area, evd_csystem, evd_tooltip, evd_id, evd_dynamic_csystem, evd_tab;
	static evalue_def_t *last_evalue_def() { return &evd_tab; }
};

#endif
