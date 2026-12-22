// monst_pigoid3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_PIGOID3_E_H
#define GAME_MONST_PIGOID3_E_H
#include "game/gen/class_129cd8.h"

extern const char *classname_monst_pigoid3;

class monst_pigoid3_e : public class_129cd8 {	// size 0x135c
public:
	virtual const char *get_classname() { return classname_monst_pigoid3; }
	virtual const char *get_default_name() { return classname_monst_pigoid3; }
	virtual void init();
	virtual void vf_186();
};

#endif
