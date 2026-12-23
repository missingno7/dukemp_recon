// monst_hovermech1: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_HOVERMECH1_E_H
#define GAME_MONST_HOVERMECH1_E_H
#include "game/gen/class_129970.h"

extern const char *classname_monst_hovermech1;

class monst_hovermech1_e : public class_129970 {	// size 0xf54
public:
	virtual const char *get_classname() { return classname_monst_hovermech1; }
	virtual const char *get_default_name() { return classname_monst_hovermech1; }
	virtual void init();
	virtual void touch(colldesc_t *);
	virtual bool vf_145() { return false; }
	virtual bool vf_156();
	virtual bool vf_157();
	virtual void vf_186();
};

#endif
