// ui_hdl_nuke: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_NUKE_E_H
#define GAME_UI_HDL_NUKE_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_nuke_e : public ui_handler_default_e {	// size 0x248
public:
	int field_1d4;	// 0x1d4
	int field_1d8;	// 0x1d8
	int field_1dc;	// 0x1dc
	char unk_1e0[24];
	int field_1f8;	// 0x1f8
	int field_1fc;	// 0x1fc
	int field_200;	// 0x200
	int field_204;	// 0x204
	int field_208;	// 0x208
	int field_20c;	// 0x20c
	snd_element_t *field_210;	// 0x210
	snd_element_t *field_214;	// 0x214
	snd_element_t *field_218;	// 0x218
	snd_element_t *field_21c;	// 0x21c
	skmod_anim_data_t *field_220;	// 0x220
	skmod_anim_data_t *field_224;	// 0x224
	skmod_anim_data_t *field_228;	// 0x228
	skmod_anim_data_t *field_22c;	// 0x22c
	int field_230;	// 0x230
	int field_234;	// 0x234
	int field_238;	// 0x238
	int field_23c;	// 0x23c
	int field_240;	// 0x240
	bool field_244;	// 0x244
	ui_hdl_nuke_e();
	virtual ~ui_hdl_nuke_e();
	virtual void handler();
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
};

#endif
