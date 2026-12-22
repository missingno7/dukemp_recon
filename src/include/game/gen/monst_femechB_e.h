// monst_femechB: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_FEMECHB_E_H
#define GAME_MONST_FEMECHB_E_H
#include "game/gen/monst_femech3_e.h"

extern const char *classname_monst_femechB;

class monst_femechB_e : public monst_femech3_e {	// size 0x1da8
public:
	pin_t field_1d40;	// 0x1d40
	monst_femechB_e();
	virtual ~monst_femechB_e();
	virtual const char *get_classname() { return classname_monst_femechB; }
	virtual const char *get_default_name() { return classname_monst_femechB; }
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
};

#endif
