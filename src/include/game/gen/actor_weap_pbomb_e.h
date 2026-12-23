// actor_weap_pbomb: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_PBOMB_E_H
#define GAME_ACTOR_WEAP_PBOMB_E_H
#include "game/gen/class_131108.h"

extern const char *classname_actor_weap_pbomb;
extern const char *classname_explo_effect1;

class actor_weap_pbomb_e : public class_131108 {	// size 0xc4c
public:
	int field_bcc;	// 0xbcc
	bool field_bd0;	// 0xbd0
	int field_bd4;	// 0xbd4
	int field_bd8;	// 0xbd8
	int field_bdc;	// 0xbdc
	int field_be0;	// 0xbe0
	int field_be4;	// 0xbe4
	int field_be8;	// 0xbe8
	int field_bec;	// 0xbec
	int field_bf0;	// 0xbf0
	int field_bf4;	// 0xbf4
	int field_bf8;	// 0xbf8
	int field_bfc;	// 0xbfc
	float field_c00;	// 0xc00
	float field_c04;	// 0xc04
	float field_c08;	// 0xc08
	float field_c0c;	// 0xc0c
	float field_c10;	// 0xc10
	float field_c14;	// 0xc14
	float field_c18;	// 0xc18
	float field_c1c;	// 0xc1c
	float field_c20;	// 0xc20
	float field_c24;	// 0xc24
	float field_c28;	// 0xc28
	float field_c2c;	// 0xc2c
	float field_c30;	// 0xc30
	float field_c34;	// 0xc34
	int field_c38;	// 0xc38
	char unk_c3c[7];
	bool field_c43;	// 0xc43
	float field_c44;	// 0xc44
	int field_c48;	// 0xc48
	actor_weap_pbomb_e();
	virtual ~actor_weap_pbomb_e();
	virtual const char *get_classname() { return classname_actor_weap_pbomb; }
	virtual const char *get_default_name() { return classname_actor_weap_pbomb; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void vf_128();
	virtual void vf_131(int a1);
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
};

#endif
