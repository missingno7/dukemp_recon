// actor_proj_fm_bolt2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_FM_BOLT2_E_H
#define GAME_ACTOR_PROJ_FM_BOLT2_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_fm_bolt2;

class actor_proj_fm_bolt2_e : public class_12da78 {	// size 0x12e8
public:
	bool field_bd4;	// 0xbd4
	char unk_bd5[151];
	bool field_c6c;	// 0xc6c
	float field_c70;	// 0xc70
	float field_c74;	// 0xc74
	float field_c78;	// 0xc78
	float field_c7c;	// 0xc7c
	float field_c80;	// 0xc80
	float field_c84;	// 0xc84
	char unk_c88[1628];
	int field_12e4;	// 0x12e4
	actor_proj_fm_bolt2_e();
	virtual ~actor_proj_fm_bolt2_e();
	virtual const char *get_classname() { return classname_actor_proj_fm_bolt2; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	void sub_3d850(int a1, int a2, int a3, int a4);
};

#endif
