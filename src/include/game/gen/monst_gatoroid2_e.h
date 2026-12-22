// monst_gatoroid2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_GATOROID2_E_H
#define GAME_MONST_GATOROID2_E_H
#include "game/gen/class_1284e8.h"

extern const char *classname_monst_gatoroid2;

class monst_gatoroid2_e : public class_1284e8 {	// size 0x1000
public:
	virtual const char *get_classname() { return classname_monst_gatoroid2; }
	virtual const char *get_default_name() { return classname_monst_gatoroid2; }
	virtual void init();
};

#endif
