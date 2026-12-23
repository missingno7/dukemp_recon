// actor_jetpack: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_JETPACK_E_H
#define GAME_ACTOR_JETPACK_E_H
#include "game/gen/actor_model_e.h"

extern const char *classname_actor_jetpack;

class actor_jetpack_e : public actor_model_e {	// size 0xbf0
public:
	char unk_b00[4];
	float field_b04;	// 0xb04
	int field_b08;	// 0xb08: 1 up, 2 forward
	char unk_b0c[76];
	skmod_model_t *field_b58;	// 0xb58
	char unk_b5c[128];
	bool field_bdc;	// 0xbdc
	char unk_bdd[19];
	actor_jetpack_e();
	virtual ~actor_jetpack_e();
	virtual const char *get_classname() { return classname_actor_jetpack; }
	virtual const char *get_default_name() { return classname_actor_jetpack; }
	virtual void c_handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	void sub_6d610();
	void sub_6d6b0();
	void sub_6d7c0();
};

#endif
