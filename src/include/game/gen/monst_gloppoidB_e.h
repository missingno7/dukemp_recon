// monst_gloppoidB: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_GLOPPOIDB_E_H
#define GAME_MONST_GLOPPOIDB_E_H
#include "game/gen/monst_gloppoid3_e.h"

extern const char *classname_monst_gloppoidB;

class monst_gloppoidB_e : public monst_gloppoid3_e {	// size 0xf94
public:
	pin_t field_f2c;	// 0xf2c
	monst_gloppoidB_e();
	virtual ~monst_gloppoidB_e();
	virtual const char *get_classname() { return classname_monst_gloppoidB; }
	virtual const char *get_default_name() { return classname_monst_gloppoidB; }
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
};

#endif
