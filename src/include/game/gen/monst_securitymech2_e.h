// monst_securitymech2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_SECURITYMECH2_E_H
#define GAME_MONST_SECURITYMECH2_E_H
#include "game/gen/class_12b4d8.h"

extern const char *classname_monst_securitymech2;

class monst_securitymech2_e : public class_12b4d8 {	// size 0xf68
public:
	float field_f60;	// 0xf60
	int field_f64;	// 0xf64
	virtual const char *get_classname() { return classname_monst_securitymech2; }
	virtual const char *get_default_name() { return classname_monst_securitymech2; }
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_186();
};

#endif
