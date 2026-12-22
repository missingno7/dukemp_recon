// monst_femech2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_FEMECH2_E_H
#define GAME_MONST_FEMECH2_E_H
#include "game/gen/class_127ab0.h"

extern const char *classname_actor_proj_fm_bolt2;
extern const char *classname_monst_femech2;

class monst_femech2_e : public class_127ab0 {	// size 0x1d40
public:
	int field_f08;	// 0xf08
	char unk_f0c[3636];
	virtual const char *get_classname() { return classname_monst_femech2; }
	virtual const char *get_default_name() { return classname_monst_femech2; }
	virtual void init();
	virtual void vf_199(int a1);
};

#endif
