// monst_rat: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_RAT_E_H
#define GAME_MONST_RAT_E_H
#include "game/gen/class_12c940.h"

extern const char *classname_monst_rat;

class monst_rat_e : public class_12c940 {	// size 0xef0
public:
	monst_rat_e();
	virtual ~monst_rat_e();
	virtual const char *get_classname() { return classname_monst_rat; }
	virtual const char *get_default_name() { return classname_monst_rat; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_192(bool a1, bool a2, int a3, int a4);
	virtual const char *vf_204();
	virtual monst_anim_set_t *vf_206();
};

#endif
