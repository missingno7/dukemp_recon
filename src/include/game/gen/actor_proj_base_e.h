// actor_proj_base: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_BASE_E_H
#define GAME_ACTOR_PROJ_BASE_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_base;

class actor_proj_base_e : public class_12da78 {	// size 0xdfc
public:
	int field_bd4;	// 0xbd4
	char unk_bd8[232];
	c_item_t *field_cc0;	// 0xcc0
	char unk_cc4[260];
	c_item_t *field_dc8;	// 0xdc8
	char unk_dcc[44];
	float field_df8;	// 0xdf8
	actor_proj_base_e();
	virtual ~actor_proj_base_e();
	virtual const char *get_classname() { return classname_actor_proj_base; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_131(int a1, int a2);
	virtual void vf_136();	// slot 136
	bool sub_39860(int a1);
	void sub_3a2f0();
	void sub_3a580();
};

#endif
