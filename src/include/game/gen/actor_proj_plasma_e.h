// actor_proj_plasma: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_PLASMA_E_H
#define GAME_ACTOR_PROJ_PLASMA_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_plasma;

class actor_proj_plasma_e : public class_12da78 {	// size 0x27d8
public:
	char unk_bd4[8];
	bool field_bdc;	// 0xbdc
	int field_be0;	// 0xbe0
	char unk_be4[7148];
	int field_27d0;	// 0x27d0
	char unk_27d4[4];
	actor_proj_plasma_e();
	virtual ~actor_proj_plasma_e();
	virtual const char *get_classname() { return classname_actor_proj_plasma; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_131(int a1, int a2);
	virtual void vf_136();	// slot 136
	void sub_4e6b0();
	void sub_4e8f0();
	void sub_4ead0();
	void sub_4eb30();
	void sub_4ebf0();
	void sub_4ecc0();
};

#endif
