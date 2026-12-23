// monst_gatoroid3: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_GATOROID3_E_H
#define GAME_MONST_GATOROID3_E_H
#include "game/gen/class_1284e8.h"

extern const char *classname_actor_debris;
extern const char *classname_monst_gatoroid3;

class monst_gatoroid3_e : public class_1284e8 {	// size 0x1000
public:
	virtual const char *get_classname() { return classname_monst_gatoroid3; }
	virtual const char *get_default_name() { return classname_monst_gatoroid3; }
	virtual void init();
	virtual void touch(colldesc_t *);
	virtual bool vf_145();
	virtual void vf_170();
	virtual void vf_175();
	virtual bool vf_202(int new_anim);
};

#endif
