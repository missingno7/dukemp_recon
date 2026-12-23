// monst_gator: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_GATOR_E_H
#define GAME_MONST_GATOR_E_H
#include "game/gen/class_12c940.h"

extern const char *classname_monst_gator;

class monst_gator_e : public class_12c940 {	// size 0xef0
public:
	static monst_anim_set_t anims;	// 0x17f820
	monst_gator_e();
	virtual ~monst_gator_e();
	virtual const char *get_classname() { return classname_monst_gator; }
	virtual const char *get_default_name() { return classname_monst_gator; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual const char *vf_204() { return "gator_anims"; }
	virtual monst_anim_set_t *vf_206() { return &anims; }
};

#endif
