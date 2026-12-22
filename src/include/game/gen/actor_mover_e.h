// actor_mover: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_MOVER_E_H
#define GAME_ACTOR_MOVER_E_H
#include "game/gen/actor_model_e.h"

extern const char *classname_actor_mover;

class actor_mover_e : public actor_model_e {	// size 0xb1c
public:
	bool field_b00;	// 0xb00
	bool field_b01;	// 0xb01
	bool field_b02;	// 0xb02
	bool field_b03;	// 0xb03
	float field_b04;	// 0xb04
	float field_b08;	// 0xb08
	int field_b0c;	// 0xb0c
	int field_b10;	// 0xb10
	int field_b14;	// 0xb14
	char unk_b18[4];
	actor_mover_e();
	virtual ~actor_mover_e();
	virtual const char *get_classname() { return classname_actor_mover; }
	virtual void c_handler();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_95();
	virtual void vf_96();
	virtual void vf_99(int a1);
	virtual void vf_128(const vec3_t &a1);	// slot 128
	virtual void vf_129(int a1);	// slot 129
	virtual void vf_130();	// slot 130
	void sub_90720(void *a1, int a2);
	void sub_90d80();
	void sub_91210();
};

#endif
