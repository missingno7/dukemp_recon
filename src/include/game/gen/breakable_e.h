// breakable: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BREAKABLE_E_H
#define GAME_BREAKABLE_E_H
#include "game/gen/class_145ea0.h"

class breakable_e : public class_145ea0 {	// size 0xbe0
public:
	int health;	// 0xb08
	float field_b0c;	// 0xb0c
	pin_t break_;	// 0xb10
	pin_t broken;	// 0xb78
	breakable_e();
	virtual ~breakable_e();
	virtual const char *get_classname() { return "breakable"; }
	virtual const char *get_default_name() { return "breakable"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void net_recv_update(bool);
	virtual void damage(object_e *, float);
	virtual bool vf_108() { return broken.value; }	// slot 108
	virtual void vf_109(float amount);	// slot 109
	virtual void vf_110();	// slot 110
	virtual void vf_111();	// slot 111
	void sub_f1400();
	virtual evalue_def_t *get_evalue_root() { return &evd_health; }
	static evalue_def_t evd_health;
	static evalue_def_t *last_evalue_def() { return &evd_health; }
};

#endif
