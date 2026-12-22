// monst_securitymech1: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_SECURITYMECH1_E_H
#define GAME_MONST_SECURITYMECH1_E_H
#include "game/gen/class_12b4d8.h"

extern const char *classname_monst_securitymech1;

class monst_securitymech1_e : public class_12b4d8 {	// size 0xf60
public:
	virtual const char *get_classname() { return classname_monst_securitymech1; }
	virtual const char *get_default_name() { return classname_monst_securitymech1; }
	virtual void init();
};

#endif
