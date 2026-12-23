// monst_roachoid3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_ROACHOID3_E_H
#define GAME_MONST_ROACHOID3_E_H
#include "game/gen/class_12aab0.h"

extern const char *classname_monst_roachoid3;

class monst_roachoid3_e : public class_12aab0 {	// size 0xef4
public:
	bool ducked;	// 0xeec
	float duck_time;	// 0xef0, -1: none
	virtual const char *get_classname() { return classname_monst_roachoid3; }
	virtual const char *get_default_name() { return classname_monst_roachoid3; }
	virtual void c_handler();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual void vf_152();
	virtual void vf_168();
	virtual bool vf_180();
	virtual void vf_199(int a1);
	virtual void vf_201(int a1);
	virtual void vf_205();
};

#endif
