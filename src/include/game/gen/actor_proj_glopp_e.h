// actor_proj_glopp: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_GLOPP_E_H
#define GAME_ACTOR_PROJ_GLOPP_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_glopp;

class actor_proj_glopp_e : public class_12da78 {	// size 0x1040
public:
	char unk_bd4[100];
	float field_c38;	// 0xc38
	float field_c3c;	// 0xc3c
	char unk_c40[20];
	int type;	// 0xc54
	bool silent;	// 0xc58
	int replicate;	// 0xc5c
	char unk_c60[16];
	const void *field_c70;	// 0xc70
	char unk_c74[972];
	actor_proj_glopp_e();
	virtual ~actor_proj_glopp_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_replicate; }
	virtual const char *get_classname() { return classname_actor_proj_glopp; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int a1, float a2, int a3, int a4, int a5);
	virtual void vf_128(const vec3_t &a1);
	void sub_3e440();
	float sub_3fbd0(const void *a1);
	void sub_3fbe0();
	static evalue_def_t evd_type, evd_silent, evd_replicate;
	static evalue_def_t *last_evalue_def() { return &evd_replicate; }
};

#endif
