// actor_weap_pcannon: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_PCANNON_E_H
#define GAME_ACTOR_WEAP_PCANNON_E_H
#include "game/gen/class_131598.h"

extern const char *classname_actor_weap_pcannon;

class actor_weap_pcannon_e : public class_131598 {	// size 0xccc
public:
	char unk_be4[16];
	int field_bf4;	// 0xbf4
	int field_bf8;	// 0xbf8
	int field_bfc;	// 0xbfc
	int field_c00;	// 0xc00
	int field_c04;	// 0xc04
	int field_c08;	// 0xc08
	int field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	int field_c14;	// 0xc14
	int field_c18;	// 0xc18
	int field_c1c;	// 0xc1c
	int field_c20;	// 0xc20
	bool field_c24;	// 0xc24
	int field_c28;	// 0xc28
	int field_c2c;	// 0xc2c
	int field_c30;	// 0xc30
	int field_c34;	// 0xc34
	int field_c38;	// 0xc38
	int field_c3c;	// 0xc3c
	char unk_c40[1];
	bool field_c41;	// 0xc41
	float field_c44;	// 0xc44
	float field_c48;	// 0xc48
	float field_c4c;	// 0xc4c
	float field_c50;	// 0xc50
	float field_c54;	// 0xc54
	int field_c58;	// 0xc58
	int field_c5c;	// 0xc5c
	int field_c60;	// 0xc60
	int field_c64;	// 0xc64
	int field_c68;	// 0xc68
	int field_c6c;	// 0xc6c
	int field_c70;	// 0xc70
	int field_c74;	// 0xc74
	int field_c78;	// 0xc78
	int field_c7c;	// 0xc7c
	int field_c80;	// 0xc80
	int field_c84;	// 0xc84
	int field_c88;	// 0xc88
	int field_c8c;	// 0xc8c
	int field_c90;	// 0xc90
	int field_c94;	// 0xc94
	int field_c98;	// 0xc98
	int field_c9c;	// 0xc9c
	int field_ca0;	// 0xca0
	int field_ca4;	// 0xca4
	int field_ca8;	// 0xca8
	int field_cac;	// 0xcac
	int field_cb0;	// 0xcb0
	int field_cb4;	// 0xcb4
	int field_cb8;	// 0xcb8
	int field_cbc;	// 0xcbc
	int field_cc0;	// 0xcc0
	int field_cc4;	// 0xcc4
	int field_cc8;	// 0xcc8
	actor_weap_pcannon_e();
	virtual ~actor_weap_pcannon_e();
	virtual const char *get_classname() { return classname_actor_weap_pcannon; }
	virtual const char *get_default_name() { return classname_actor_weap_pcannon; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void sub_58720();
};

#endif
