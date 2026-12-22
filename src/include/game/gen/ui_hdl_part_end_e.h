// ui_hdl_part_end: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_PART_END_E_H
#define GAME_UI_HDL_PART_END_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_part_end_e : public ui_handler_default_e {	// size 0x3b0
public:
	int field_1d4;	// 0x1d4
	int field_1d8;	// 0x1d8
	char unk_1dc[24];
	snd_element_t *field_1f4;	// 0x1f4
	snd_element_t *field_1f8;	// 0x1f8
	snd_element_t *field_1fc;	// 0x1fc
	snd_element_t *field_200;	// 0x200
	char unk_204[412];
	int field_3a0;	// 0x3a0
	char unk_3a4[12];
	ui_hdl_part_end_e();
	virtual ~ui_hdl_part_end_e();
	virtual void handler();
	virtual bool vf_65(ui_view_e *view, int message, void *a3, void *a4);
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
	virtual void vf_76();	// slot 76
	virtual void vf_77();	// slot 77
	virtual void vf_78();	// slot 78
	virtual void vf_79();	// slot 79
	virtual void vf_80(int a1);	// slot 80
	virtual void vf_81(int a1);	// slot 81
	virtual void vf_82(int a1);	// slot 82
	virtual void vf_83(int a1);	// slot 83
	virtual void vf_84(int a1, int a2, int a3, int a4, int a5);	// slot 84
};

#endif
