// monst_talker_mgr: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_TALKER_MGR_E_H
#define GAME_MONST_TALKER_MGR_E_H
#include "game/gen/class_137000.h"

class class_12b838;
extern const char *classname_monst_talker_mgr;

class monst_talker_mgr_e : public class_137000 {	// size 0xa74
public:
	int field_a64;	// 0xa64
	int field_a68;	// 0xa68
	int field_a6c;	// 0xa6c
	int field_a70;	// 0xa70
	monst_talker_mgr_e();
	virtual ~monst_talker_mgr_e();
	virtual const char *get_classname() { return classname_monst_talker_mgr; }
	virtual const char *get_default_name() { return classname_monst_talker_mgr; }
	virtual void c_handler();
	void sub_38ae0(class_12b838 *a1, int a2);
};

#endif
