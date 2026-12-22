// actor_weap_base: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_BASE_E_H
#define GAME_ACTOR_WEAP_BASE_E_H
#include "game/gen/class_131598.h"

extern const char *classname_actor_weap_base;

class actor_weap_base_e : public class_131598 {	// size 0xc68
public:
	char unk_bd8[28];
	int field_bf4;	// 0xbf4
	int field_bf8;	// 0xbf8
	int field_bfc;	// 0xbfc
	int field_c00;	// 0xc00
	int field_c04;	// 0xc04
	int field_c08;	// 0xc08
	int field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	bool field_c14;	// 0xc14
	int field_c18;	// 0xc18
	float field_c1c;	// 0xc1c
	float field_c20;	// 0xc20
	int field_c24;	// 0xc24
	int field_c28;	// 0xc28
	int field_c2c;	// 0xc2c
	int field_c30;	// 0xc30
	int field_c34;	// 0xc34
	int field_c38;	// 0xc38
	int field_c3c;	// 0xc3c
	int field_c40;	// 0xc40
	int field_c44;	// 0xc44
	int field_c48;	// 0xc48
	int field_c4c;	// 0xc4c
	int field_c50;	// 0xc50
	int field_c54;	// 0xc54
	int field_c58;	// 0xc58
	int field_c5c;	// 0xc5c
	int field_c60;	// 0xc60
	int field_c64;	// 0xc64
	actor_weap_base_e();
	virtual ~actor_weap_base_e();
	virtual const char *get_classname() { return classname_actor_weap_base; }
	virtual const char *get_default_name() { return classname_actor_weap_base; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_133(int a1, int a2);
	virtual void vf_140(const char *a1, int a2);
	void sub_53c30();
	void sub_53d00();
	void sub_53f00();
};

#endif
