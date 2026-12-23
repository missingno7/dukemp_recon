// ui_modelview: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_MODELVIEW_E_H
#define GAME_UI_MODELVIEW_E_H
#include "game/gen/ui_view_e.h"

class ui_modelview_e : public ui_view_e {	// size 0x4b0
public:
	char model[64];	// 0x1e4
	char skins[10][64];	// 0x224
	int skins_count;	// 0x4a4
	c_item_t *field_4a8;	// 0x4a8
	int field_4ac;	// 0x4ac
	ui_modelview_e();
	virtual ~ui_modelview_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_skins; }
	virtual const char *get_classname() { return "ui_modelview"; }
	virtual void handler();
	virtual void init();
	virtual void vf_70();
	virtual bool vf_72(const char *a1);
	virtual void vf_84(const char *a1);	// slot 84
	virtual void vf_85(const char *name);	// slot 85
	virtual void vf_86(int index, const char *skin);	// slot 86
	virtual int vf_87(int a1);	// slot 87
	void sub_11d350();
	static evalue_def_t evd_model, evd_skins;
	static evalue_def_t *last_evalue_def() { return &evd_skins; }
};

#endif
