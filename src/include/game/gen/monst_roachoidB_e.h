// monst_roachoidB: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_ROACHOIDB_E_H
#define GAME_MONST_ROACHOIDB_E_H
#include "game/gen/monst_roachoid3_e.h"

extern const char *classname_monst_roachoidB;

class spawner_entity_e;

class monst_roachoidB_e : public monst_roachoid3_e {	// size 0xf8c
public:
	pin_t activate;	// 0xef4
	spawner_entity_e *left_spawner;	// 0xf5c
	spawner_entity_e *right_spawner;	// 0xf60
	bool to_right;	// 0xf64, the glopp flies to the right spawner
	actor_proj_glopp_e *glopp;	// 0xf68, on its way to a spawner
	vec3_t glopp_from;	// 0xf6c
	vec3_t glopp_to;	// 0xf78
	float glopp_time;	// 0xf84
	float glopp_dist;	// 0xf88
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
