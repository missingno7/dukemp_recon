// actor_weap_x3000: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_X3000_E_H
#define GAME_ACTOR_WEAP_X3000_E_H
#include "game/gen/class_131598.h"

extern const char *classname_actor_weap_x3000;

class actor_weap_x3000_e : public class_131598 {	// size 0xc48
public:
	char unk_bf4[12];
	int field_c00;	// 0xc00
	int field_c04;	// 0xc04
	int field_c08;	// 0xc08
	int field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	int field_c14;	// 0xc14
	int field_c18;	// 0xc18
	int field_c1c;	// 0xc1c
	int field_c20;	// 0xc20
	int field_c24;	// 0xc24
	int field_c28;	// 0xc28
	int field_c2c;	// 0xc2c
	int field_c30;	// 0xc30
	int field_c34;	// 0xc34
	int field_c38;	// 0xc38
	int field_c3c;	// 0xc3c
	char unk_c40[4];
	int field_c44;	// 0xc44
	actor_weap_x3000_e();
	virtual ~actor_weap_x3000_e();
	virtual const char *get_classname() { return classname_actor_weap_x3000; }
	virtual const char *get_default_name() { return classname_actor_weap_x3000; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_140(const char *key, def_obj_t *def);
	void sub_5c820();
	void sub_5c8f0();
	void sub_5ca30();
	void sub_5ce30();
	void sub_5cf40(const vec3_t *a1);
};

#endif
