// ui_frame: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_FRAME_E_H
#define GAME_UI_FRAME_E_H
#include "p3/p3_pml.h"
#include "game/gen/ui_view_e.h"

struct frame_part_t {	// one image of the frame, name ours
	c_item_t *item;
	int width, height;	// HYPOTHESIS
};

class ui_frame_e : public ui_view_e {	// size 0x488
public:
	unsigned long color;	// 0x1e4
	dstring_t corner;	// 0x1e8
	dstring_t vline;	// 0x1ec
	dstring_t hline;	// 0x1f0
	dstring_t vtip;	// 0x1f4
	dstring_t htip;	// 0x1f8
	dstring_t inside;	// 0x1fc
	float hrep;	// 0x200
	float vrep;	// 0x204
	bool tile;	// 0x208
	unsigned char color_flags;	// 0x209
	bool cached[17];	// 0x20a
	char unk_21b[1];
	pml_buffer_t buffers[17];	// 0x21c
	frame_part_t parts[6];	// 0x43c
	bool field_484;	// 0x484
	bool field_485;	// 0x485
	char unk_486[2];
	ui_frame_e();
	virtual ~ui_frame_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_tile; }
	virtual const char *get_classname() { return "ui_frame"; }
	virtual void handler();
	virtual void init();
	virtual void vf_70();
	virtual void vf_78(ui_event_t *event);
	virtual void vf_83(int a1);
	static evalue_def_t evd_color, evd_corner, evd_vline, evd_hline, evd_vtip, evd_htip, evd_inside, evd_hrep, evd_vrep, evd_tile;
	static evalue_def_t *last_evalue_def() { return &evd_tile; }
};

#endif
