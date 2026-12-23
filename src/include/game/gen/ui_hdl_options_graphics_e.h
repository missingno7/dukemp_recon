// ui_hdl_options_graphics: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_OPTIONS_GRAPHICS_E_H
#define GAME_UI_HDL_OPTIONS_GRAPHICS_E_H
#include "game/gen/ui_handler_default_e.h"

class def_obj_t;

// What a preset of the definition file "setting" describes. Names ours.
struct graphics_settings_t {	// size 0x14
	int mode;	// 0x0: index of the video mode
	int tex_quality;	// 0x4: 0 default, 1 16 bit, 2 32 bit
	int tex_detail;	// 0x8
	int tex_filter;	// 0xc: 4 bilinear, 5 trilinear
	int effects;	// 0x10
	bool read(r_renderer_t *renderer, def_obj_t *def);	// 0xa7520
	void set_mode(r_renderer_t *renderer, const char *name);	// 0xa75d0
	bool matches(r_renderer_t *renderer, def_obj_t *def);	// 0xa7650
};

class ui_hdl_options_graphics_e : public ui_handler_default_e {	// size 0x208
public:
	int device_index;	// 0x1d4; names of the members are ours
	int renderer_index;	// 0x1d8
	graphics_settings_t settings;	// 0x1dc
	int mode_count;	// 0x1f0
	int *modes;	// 0x1f4: video modes with the shape 4:3
	int fullscreen;	// 0x1f8
	float gamma;	// 0x1fc: value at the start
	r_device_t *device;	// 0x200
	r_renderer_t *renderer;	// 0x204
	ui_hdl_options_graphics_e();
	virtual ~ui_hdl_options_graphics_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual void vf_70();
	void update_device();	// 0xa77f0
	void update_renderer();	// 0xa78e0
	void update_fullscreen();	// 0xa7ab0
	void update_mode();	// 0xa7b90
	void update_tex_quality();	// 0xa7c60
	void update_tex_filter();	// 0xa7d60
	void update_preset();	// 0xa7e50
	void next_preset();	// 0xa7f70
	void update_settings();	// 0xa8070
	void read_settings();	// 0xa8130
	bool accept();	// 0xa83c0
	bool restore_gamma();	// 0xa8860
	bool has_mode(int mode);	// 0xa8c10
	bool is_mode_shown(r_mode_t *mode);	// 0xa8c40
	void find_device();	// 0xa8c70
	void find_renderer();	// 0xa8cd0
};

#endif
