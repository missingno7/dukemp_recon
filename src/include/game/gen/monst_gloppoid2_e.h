// monst_gloppoid2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_GLOPPOID2_E_H
#define GAME_MONST_GLOPPOID2_E_H
#include "game/gen/class_128f48.h"

extern const char *classname_monst_gloppoid2;

class monst_gloppoid2_e : public class_128f48 {	// size 0xf14
public:
	virtual const char *get_classname() { return classname_monst_gloppoid2; }
	virtual const char *get_default_name() { return classname_monst_gloppoid2; }
};

#endif
