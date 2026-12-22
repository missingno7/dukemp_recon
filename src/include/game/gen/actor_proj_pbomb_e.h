// actor_proj_pbomb: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_PBOMB_E_H
#define GAME_ACTOR_PROJ_PBOMB_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_explo;
extern const char *classname_actor_proj_pbomb;

class actor_proj_pbomb_e : public class_12da78 {	// size 0xc44
public:
	char unk_bd4[12];
	bool field_be0;	// 0xbe0
	int field_be4;	// 0xbe4
	int field_be8;	// 0xbe8
	int field_bec;	// 0xbec
	float field_bf0;	// 0xbf0
	int field_bf4;	// 0xbf4
	int field_bf8;	// 0xbf8
	bool field_bfc;	// 0xbfc
	float field_c00;	// 0xc00
	float field_c04;	// 0xc04
	float field_c08;	// 0xc08
	bool field_c0c;	// 0xc0c
	bool field_c0d;	// 0xc0d
	char unk_c0e[18];
	int field_c20;	// 0xc20
	int field_c24;	// 0xc24
	int field_c28;	// 0xc28
	float field_c2c;	// 0xc2c
	float field_c30;	// 0xc30
	bool field_c34;	// 0xc34
	snd_element_t *field_c38;	// 0xc38
	actor_proj_pbomb_e *field_c3c;	// 0xc3c: next group of bombs
	int field_c40;	// 0xc40
	actor_proj_pbomb_e();
	virtual ~actor_proj_pbomb_e();
	virtual const char *get_classname() { return classname_actor_proj_pbomb; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_132();
	virtual void vf_134(const vec3_t &a1);
	virtual void vf_136();	// slot 136
	void sub_4b220();
	void sub_4b8c0();
};

#endif
