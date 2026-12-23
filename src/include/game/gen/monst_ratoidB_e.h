// monst_ratoidB: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_RATOIDB_E_H
#define GAME_MONST_RATOIDB_E_H
#include "game/gen/monst_ratoid3_e.h"

extern const char *classname_monst_ratoidB;

class monst_ratoidB_e : public monst_ratoid3_e {	// size 0xf58
public:
	pin_t activate;	// 0xef0
	monst_ratoidB_e();
	virtual ~monst_ratoidB_e();
	virtual const char *get_classname() { return classname_monst_ratoidB; }
	virtual const char *get_default_name() { return classname_monst_ratoidB; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_153();
	virtual bool vf_162();
	virtual entity_t *vf_214();
};

#endif
