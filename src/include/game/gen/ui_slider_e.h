// ui_slider: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_SLIDER_E_H
#define GAME_UI_SLIDER_E_H
#include "game/gen/ui_view_e.h"
#include "p3/p3_pml.h"
#include "p3/p3_math.h"

class ui_view_e;
class ui_slider_e : public ui_view_e {	// size 0x2e0
public:
	dstring_t background;	// 0x1e4
	dstring_t s_pml;	// 0x1e8
	dstring_t n_pml;	// 0x1ec
	dstring_t p_pml;	// 0x1f0
	dstring_t d_pml;	// 0x1f4
	unsigned char n_pml_flags;	// 0x1f8
	unsigned char s_pml_flags;	// 0x1f9
	unsigned char d_pml_flags;	// 0x1fa
	unsigned char p_pml_flags;	// 0x1fb
	unsigned char background_flags;	// 0x1fc
	bool action_on_drag;	// 0x1fd
	bool cached[5];	// 0x1fe: buffers hold the rendered text
	pml_buffer_t buffers[5];	// 0x204
	rect_t handle;	// 0x2a4: union of the handle markups
	rect_t track;	// 0x2b4
	int track_length;	// 0x2c4
	int vertical;	// 0x2c8
	int min_value;	// 0x2cc
	int max_value;	// 0x2d0
	float position;	// 0x2d4: 0..1
	int field_2d8;	// 0x2d8: notify once the window is gone
	bool field_2dc;	// 0x2dc
	ui_slider_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_action_on_drag; }
	virtual const char *get_classname() { return "ui_slider"; }
	virtual void handler();
	virtual void vf_70();
	virtual bool vf_72(const char *a1);
	virtual void vf_78(ui_event_t *event);
	virtual bool vf_80(ui_view_e *view, int message, void *a3, void *a4);
	virtual void vf_83(int flags);
	virtual int vf_84(int value);	// slot 84
	virtual int vf_85(int value);	// slot 85
	virtual int vf_86(int value);	// slot 86
	virtual int vf_87();	// slot 87
	void drag(float x, float y);	// 0x118d90, names of the helpers are ours
	int value_at(int pos);
	static evalue_def_t evd_background, evd_s_pml, evd_n_pml, evd_p_pml, evd_d_pml, evd_action_on_drag;
	static evalue_def_t *last_evalue_def() { return &evd_action_on_drag; }
};

#endif
