// ui_group: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_GROUP_E_H
#define GAME_UI_GROUP_E_H
#include "game/gen/ui_view_e.h"

class ui_group_e : public ui_view_e {	// size 0x1e8
public:
	bool clip;	// 0x1e4
	ui_group_e();
	ui_view_e *get_prev_child(ui_view_e *child);	// 0x114210, name ours
	ui_view_e *get_next_child(ui_view_e *child);	// 0x114230, name ours
	ui_view_e *get_last_child();	// 0x114250, name ours
	virtual evalue_def_t *get_evalue_root() { return &evd_clip; }
	virtual const char *get_classname() { return "ui_group"; }
	virtual void handler();
	virtual void vf_70();
	virtual bool vf_72(const char *a1);
	virtual ui_view_e *vf_74(int a1);
	virtual void vf_75(int a1);
	virtual void vf_78(int a1);
	virtual void vf_83(char flags);
	virtual void vf_84(int a1, int a2);	// slot 84
	virtual void vf_85(int a1);	// slot 85
	virtual bool vf_86(int a1, bool a2);	// slot 86
	virtual bool vf_87(int a1);	// slot 87
	static evalue_def_t evd_clip;
	static evalue_def_t *last_evalue_def() { return &evd_clip; }
};

#endif
