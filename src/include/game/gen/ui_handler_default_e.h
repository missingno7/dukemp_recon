// ui_handler_default: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HANDLER_DEFAULT_E_H
#define GAME_UI_HANDLER_DEFAULT_E_H
#include "game/gen/ui_handler_e.h"

extern const char *classname_ui_handler_default;

class ui_view_e;
class ui_handler_default_e : public ui_handler_e {	// size 0x1d4
public:
	char unk_e8[4];
	snd_element_t *field_ec;	// 0xec
	snd_element_t *field_f0;	// 0xf0
	snd_element_t *field_f4;	// 0xf4
	snd_element_t *field_f8;	// 0xf8
	unsigned int field_fc;	// 0xfc
	unsigned int field_100;	// 0x100
	unsigned int field_104;	// 0x104
	int field_108[16];	// 0x108: views without a click sound
	int field_148[16];	// 0x148: views with an accept sound
	int field_188[16];	// 0x188: views with a refusal sound
	int tooltip_view;	// 0x1c8: name ours
	float tooltip_time;	// 0x1cc: name ours
	float clock;	// 0x1d0: name ours
	ui_handler_default_e();
	virtual const char *get_classname() { return classname_ui_handler_default; }
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
	virtual void vf_71();
	virtual bool vf_75() { return false; }	// slot 75
};

#endif
