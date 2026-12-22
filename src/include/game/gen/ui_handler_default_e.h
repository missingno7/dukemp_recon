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
	int field_fc;	// 0xfc
	int field_100;	// 0x100
	int field_104;	// 0x104
	char unk_108[192];
	int field_1c8;	// 0x1c8
	char unk_1cc[4];
	int field_1d0;	// 0x1d0
	ui_handler_default_e();
	virtual const char *get_classname() { return classname_ui_handler_default; }
	virtual void handler();
	virtual bool vf_64(int id, int message, void *a3, void *a4);
	virtual bool vf_65(ui_view_e *view, int message, void *a3, void *a4);
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
	virtual void vf_71();
	virtual bool vf_75();	// slot 75
};

#endif
