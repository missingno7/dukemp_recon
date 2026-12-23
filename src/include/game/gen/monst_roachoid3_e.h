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
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual void vf_152();
	virtual void vf_168();
	virtual bool vf_180();
	virtual void vf_199(int anim);
	virtual void vf_201(int anim);
	virtual void vf_205();
};

#endif
