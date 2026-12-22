// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12D858_H
#define GAME_CLASS_12D858_H
#include "game/gen/actor_mover_e.h"

class class_12d858 : public actor_mover_e {	// size 0xb28
public:
	float field_b1c;	// 0xb1c
	float field_b20;	// 0xb20
	float field_b24;	// 0xb24
	class_12d858();
	virtual ~class_12d858();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void apply_acceleration(const vec3_t &a1);
	virtual void vf_131(int a1, int a2);	// slot 131
	virtual void vf_132();	// slot 132
	virtual void vf_133(int a1);	// slot 133
	virtual void vf_134(const vec3_t &a1);	// slot 134
	virtual void vf_135(int a1, int a2, int a3);	// slot 135
	bool sub_39670(world_e *a1, vec3_t a2, float a3, float *a4, vec3_t *a5);
	void sub_38f70();
};

#endif
