// monst_pig: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_PIG_E_H
#define GAME_MONST_PIG_E_H
#include "game/gen/class_12c940.h"

extern const char *classname_monst_pig;

class monst_pig_e : public class_12c940 {	// size 0xef0
public:
	static monst_anim_set_t anims;	// 0x17f89c
	monst_pig_e();
	virtual ~monst_pig_e();
	virtual const char *get_classname() { return classname_monst_pig; }
	virtual const char *get_default_name() { return classname_monst_pig; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual const char *vf_204() { return "pig_anims"; }
	virtual monst_anim_set_t *vf_206() { return &anims; }
};

#endif
