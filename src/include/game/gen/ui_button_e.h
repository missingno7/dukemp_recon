// ui_button: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_BUTTON_E_H
#define GAME_UI_BUTTON_E_H
#include "game/gen/ui_view_e.h"
#include "p3/p3_pml.h"

class ui_view_e;
class ui_button_e : public ui_view_e {	// size 0x308
public:
	dstring_t n_pml;	// 0x1e4
	dstring_t s_pml;	// 0x1e8
	dstring_t s2_pml;	// 0x1ec
	dstring_t d_pml;	// 0x1f0
	dstring_t p_pml;	// 0x1f4
	dstring_t commands[16];	// 0x1f8
	char type[16];	// 0x238
	unsigned char n_pml_flags;	// 0x248
	unsigned char s_pml_flags;	// 0x249
	unsigned char s2_pml_flags;	// 0x24a
	unsigned char d_pml_flags;	// 0x24b
	unsigned char p_pml_flags;	// 0x24c
	int commands_count;	// 0x250
	bool field_254;	// 0x254
	int field_258;	// 0x258: 0 push, 1 check, 2 radio
	bool cached[5];	// 0x25c
	pml_buffer_t buffers[5];	// 0x264
	bool field_304;	// 0x304
	ui_button_e();
	virtual ~ui_button_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_type; }
	virtual const char *get_classname() { return "ui_button"; }
	virtual void handler();
	virtual void init();
	virtual void vf_70();
	virtual bool vf_72(const char *a1);
	virtual void vf_78(ui_event_t *event);
	virtual bool vf_80(ui_view_e *view, int message, void *a3, void *a4);
	virtual void vf_83(int a1);
	virtual bool vf_84();	// slot 84
	virtual bool vf_85(bool on);	// slot 85
	virtual void vf_86();	// slot 86
	virtual void vf_87(int index, const char *command);	// slot 87
	static evalue_def_t evd_n_pml, evd_s_pml, evd_s2_pml, evd_d_pml, evd_p_pml, evd_commands, evd_type;
	static evalue_def_t *last_evalue_def() { return &evd_type; }
};

#endif
