// actor_forcefield: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_FORCEFIELD_E_H
#define GAME_ACTOR_FORCEFIELD_E_H
#include "game/gen/class_137000.h"

extern const char *classname_actor_forcefield;

class actor_forcefield_e : public class_137000 {	// size 0xf08
public:
	char unk_a64[1188];
	actor_forcefield_e();
	virtual ~actor_forcefield_e();
	virtual const char *get_classname() { return classname_actor_forcefield; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	void sub_698a0(vec3_t *a1);
};

#endif
