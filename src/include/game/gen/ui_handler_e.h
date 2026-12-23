// ui_handler: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HANDLER_E_H
#define GAME_UI_HANDLER_E_H
#include "game/game.h"

class ui_view_e;
class ui_window_e;

class ui_handler_e : public entity_t {	// size 0xe8
public:
	ui_window_e *window;	// 0xe4: name ours
	double get_time() const { return server->loc_time; }	// existence and name inferred: 0xa2fa0
	ui_handler_e();
	void set_window(ui_window_e *a1);	// 0x1166e0, name ours
	virtual const char *get_classname() { return "ui_handler"; }
	virtual void handler();
	virtual void sig_system();
	virtual void init();
	virtual bool vf_64(int id, int message, void *a3, void *a4);	// slot 64
	virtual bool vf_65(ui_view_e *view, int message, void *a3, void *a4);	// slot 65
	virtual ui_view_e *vf_66(ui_view_e *view);	// slot 66
	virtual ui_view_e *vf_67(ui_view_e *view);	// slot 67
	virtual void vf_68();	// slot 68
	virtual void vf_69();	// slot 69
	virtual void vf_70();	// slot 70
	virtual void vf_71();	// slot 71
	virtual void vf_72();	// slot 72
	virtual void vf_73();	// slot 73
	virtual void vf_74();	// slot 74
};

#endif
