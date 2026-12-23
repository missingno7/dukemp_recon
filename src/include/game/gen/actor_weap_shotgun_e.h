// actor_weap_shotgun: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_SHOTGUN_E_H
#define GAME_ACTOR_WEAP_SHOTGUN_E_H
#include "game/gen/class_131598.h"

extern const char *classname_actor_weap_shotgun;

class actor_weap_shotgun_e : public class_131598 {	// size 0xd28
public:
	int field_be4;	// 0xbe4
	int field_be8;	// 0xbe8
	int field_bec;	// 0xbec
	int field_bf0;	// 0xbf0
	int field_bf4;	// 0xbf4
	float field_bf8;	// 0xbf8
	int field_bfc;	// 0xbfc
	int field_c00;	// 0xc00
	int field_c04;	// 0xc04
	int field_c08;	// 0xc08
	bool field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	int field_c14;	// 0xc14
	float field_c18;	// 0xc18
	float field_c1c;	// 0xc1c
	int field_c20;	// 0xc20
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
	bool field_c54;	// 0xc54
	char unk_c55[79];
	int field_ca4;	// 0xca4
	int field_ca8;	// 0xca8
	float field_cac;	// 0xcac
	int field_cb0;	// 0xcb0
	int field_cb4;	// 0xcb4
	float field_cb8;	// 0xcb8
	float field_cbc;	// 0xcbc
	int field_cc0;	// 0xcc0
	float field_cc4;	// 0xcc4
	float field_cc8;	// 0xcc8
	int field_ccc;	// 0xccc
	float field_cd0;	// 0xcd0
	int field_cd4;	// 0xcd4
	int field_cd8;	// 0xcd8
	int field_cdc;	// 0xcdc
	int field_ce0;	// 0xce0
	int field_ce4;	// 0xce4
	int field_ce8;	// 0xce8
	char unk_cec[16];
	int field_cfc;	// 0xcfc
	int field_d00;	// 0xd00
	int field_d04;	// 0xd04
	int field_d08;	// 0xd08
	int field_d0c;	// 0xd0c
	int field_d10;	// 0xd10
	int field_d14;	// 0xd14
	int field_d18;	// 0xd18
	int field_d1c;	// 0xd1c
	int field_d20;	// 0xd20
	int field_d24;	// 0xd24
	actor_weap_shotgun_e();
	virtual ~actor_weap_shotgun_e();
	virtual const char *get_classname() { return classname_actor_weap_shotgun; }
	virtual const char *get_default_name() { return classname_actor_weap_shotgun; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_131(int a1);
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void sub_5b830();
	void sub_5b940();
	void sub_5bb30();
};

#endif
