// firework: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_FIREWORK_E_H
#define GAME_FIREWORK_E_H
#include "game/gen/class_137378.h"

extern const char *classname_actor_explo;
extern const char *classname_firework;

class firework_e : public class_137378 {	// size 0xb7c
public:
	firework_e();
	virtual ~firework_e();
	virtual const char *get_classname() { return classname_firework; }
	virtual const char *get_default_name() { return classname_firework; }
	virtual void init();
	virtual void touch(colldesc_t *);
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	void sub_68c80();
};

#endif
