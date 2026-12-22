// ui_fade_text: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_FADE_TEXT_E_H
#define GAME_UI_FADE_TEXT_E_H
#include "game/gen/ui_text_e.h"

class ui_fade_text_e : public ui_text_e {	// size 0x388
public:
	char unk_20c[4];
	double field_210;	// 0x210
	int field_218;	// 0x218
	float field_21c;	// 0x21c
	float field_220;	// 0x220
	float field_224;	// 0x224
	float field_228;	// 0x228
	float time;	// 0x22c
	float delay;	// 0x230
	float scale;	// 0x234
	int move_x;	// 0x238
	int move_y;	// 0x23c
	char fade_text[256];	// 0x240
	char font[64];	// 0x340
	char color[7];	// 0x380
	ui_fade_text_e();
	virtual ~ui_fade_text_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_scale; }
	virtual void handler();
	virtual void init();
	virtual void vf_84(unsigned char a1);	// slot 84
	void sub_ab8e0();
	static evalue_def_t evd_time, evd_delay, evd_move_x, evd_move_y, evd_fade_text, evd_font, evd_color, evd_scale;
	static evalue_def_t *last_evalue_def() { return &evd_scale; }
};

#endif
