// actor_proj_bullet: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_BULLET_E_H
#define GAME_ACTOR_PROJ_BULLET_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_bullet;

class actor_proj_bullet_e : public class_12da78 {	// size 0xd0c
public:
	int field_bd4;	// 0xbd4
	int field_bd8;	// 0xbd8
	int field_bdc;	// 0xbdc
	int field_be0;	// 0xbe0
	int field_be4;	// 0xbe4
	snd_element_t *field_be8;	// 0xbe8
	bool field_bec;	// 0xbec
	char unk_bed[27];
	bool field_c08;	// 0xc08
	char unk_c09[43];
	bool field_c34;	// 0xc34
	bool field_c35;	// 0xc35
	c_item_t *field_c38;	// 0xc38
	char unk_c3c[208];
	actor_proj_bullet_e();
	virtual ~actor_proj_bullet_e();
	virtual const char *get_classname() { return classname_actor_proj_bullet; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_131(int a1, int a2);
	virtual void vf_136();	// slot 136
	void sub_3a9c0();
};

#endif
