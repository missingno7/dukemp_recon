// monst_roachoidB: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_ROACHOIDB_E_H
#define GAME_MONST_ROACHOIDB_E_H
#include "game/gen/monst_roachoid3_e.h"

extern const char *classname_monst_roachoidB;

class monst_roachoidB_e : public monst_roachoid3_e {	// size 0xf8c
public:
	pin_t field_ef4;	// 0xef4
	entity_t *field_f5c;	// 0xf5c
	entity_t *field_f60;	// 0xf60
	bool field_f64;	// 0xf64
	entity_t *field_f68;	// 0xf68
	char unk_f6c[24];
	float field_f84;	// 0xf84
	char unk_f88[4];
	monst_roachoidB_e();
	virtual ~monst_roachoidB_e();
	virtual const char *get_classname() { return classname_monst_roachoidB; }
	virtual const char *get_default_name() { return classname_monst_roachoidB; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_151();
	virtual void vf_186();
	virtual void vf_205();
	void sub_297a0();
};

#endif
