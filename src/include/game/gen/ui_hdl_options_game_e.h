// ui_hdl_options_game: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_OPTIONS_GAME_E_H
#define GAME_UI_HDL_OPTIONS_GAME_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_options_game_e : public ui_handler_default_e {	// size 0x1f4
public:
	float sfx_volume;	// 0x1d4: values at the start, names of the members are ours
	float music_volume;	// 0x1d8
	int gore;	// 0x1dc
	int hints;	// 0x1e0
	int demo;	// 0x1e4: -1 without the demo
	int hud;	// 0x1e8: 1 full, 2 minimal
	int zoom_toggle;	// 0x1ec
	int autoswitch;	// 0x1f0
	ui_hdl_options_game_e();
	virtual ~ui_hdl_options_game_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual void vf_70();
	void update_texts();	// 0xa7040
	void set_text(int id, int on, const char *on_text, const char *off_text);	// 0xa7100
	void set_volumes();	// 0xa71c0
	void accept();	// 0xa7290
	void restore_volumes();	// 0xa74a0
};

#endif
