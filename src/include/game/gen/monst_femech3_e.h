// monst_femech3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_FEMECH3_E_H
#define GAME_MONST_FEMECH3_E_H
#include "game/gen/class_127ab0.h"

extern const char *classname_monst_femech3;

class monst_femech3_e : public class_127ab0 {	// size 0x1d40
public:
	virtual const char *get_classname() { return classname_monst_femech3; }
	virtual const char *get_default_name() { return classname_monst_femech3; }
	virtual void init();
	virtual void set_alpha(float alpha);
	virtual void vf_199(int anim);
};

#endif
