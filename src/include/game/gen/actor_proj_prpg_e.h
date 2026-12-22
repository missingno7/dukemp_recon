// actor_proj_prpg: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_PRPG_E_H
#define GAME_ACTOR_PROJ_PRPG_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_prpg;

class actor_proj_prpg_e : public class_12da78 {	// size 0xc08
public:
	int field_bd4;	// 0xbd4
	float field_bd8;	// 0xbd8
	int field_bdc;	// 0xbdc
	char unk_be0[12];
	int field_bec;	// 0xbec
	float field_bf0;	// 0xbf0
	int field_bf4;	// 0xbf4
	int field_bf8;	// 0xbf8
	snd_element_t *field_bfc;	// 0xbfc
	float field_c00;	// 0xc00
	bool field_c04;	// 0xc04
	actor_proj_prpg_e();
	virtual ~actor_proj_prpg_e();
	virtual const char *get_classname() { return classname_actor_proj_prpg; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void vf_136(int a1, int a2, int a3);	// slot 136
};

#endif
