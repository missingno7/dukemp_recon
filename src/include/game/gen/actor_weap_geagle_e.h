// actor_weap_geagle: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_GEAGLE_E_H
#define GAME_ACTOR_WEAP_GEAGLE_E_H
#include "game/gen/class_131598.h"

extern const char *classname_actor_weap_geagle;

class actor_weap_geagle_e : public class_131598 {	// size 0xd58
public:
	int field_be4;	// 0xbe4
	int field_be8;	// 0xbe8
	int field_bec;	// 0xbec
	int field_bf0;	// 0xbf0
	bool field_bf4;	// 0xbf4
	float field_bf8;	// 0xbf8
	float field_bfc;	// 0xbfc
	float field_c00;	// 0xc00
	int field_c04;	// 0xc04
	int field_c08;	// 0xc08
	int field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	int field_c14;	// 0xc14
	int field_c18;	// 0xc18
	bool field_c1c;	// 0xc1c
	bool field_c1d;	// 0xc1d
	bool field_c1e;	// 0xc1e
	int field_c20;	// 0xc20
	int field_c24;	// 0xc24
	float field_c28;	// 0xc28
	float field_c2c;	// 0xc2c
	float field_c30;	// 0xc30
	float field_c34;	// 0xc34
	bool field_c38;	// 0xc38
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
	int field_c68;	// 0xc68
	int field_c6c;	// 0xc6c
	int field_c70;	// 0xc70
	bool field_c74;	// 0xc74
	char unk_c75[79];
	int field_cc4;	// 0xcc4
	int field_cc8;	// 0xcc8
	float field_ccc;	// 0xccc
	int field_cd0;	// 0xcd0
	int field_cd4;	// 0xcd4
	float field_cd8;	// 0xcd8
	float field_cdc;	// 0xcdc
	int field_ce0;	// 0xce0
	float field_ce4;	// 0xce4
	float field_ce8;	// 0xce8
	int field_cec;	// 0xcec
	float field_cf0;	// 0xcf0
	int field_cf4;	// 0xcf4
	int field_cf8;	// 0xcf8
	int field_cfc;	// 0xcfc
	int field_d00;	// 0xd00
	int field_d04;	// 0xd04
	int field_d08;	// 0xd08
	char unk_d0c[16];
	int field_d1c;	// 0xd1c
	int field_d20;	// 0xd20
	int field_d24;	// 0xd24
	int field_d28;	// 0xd28
	int field_d2c;	// 0xd2c
	int field_d30;	// 0xd30
	int field_d34;	// 0xd34
	int field_d38;	// 0xd38
	int field_d3c;	// 0xd3c
	int field_d40;	// 0xd40
	int field_d44;	// 0xd44
	int field_d48;	// 0xd48
	int field_d4c;	// 0xd4c
	int field_d50;	// 0xd50
	int field_d54;	// 0xd54
	actor_weap_geagle_e();
	virtual ~actor_weap_geagle_e();
	virtual const char *get_classname() { return classname_actor_weap_geagle; }
	virtual const char *get_default_name() { return classname_actor_weap_geagle; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_131(int a1);
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void sub_54fc0();
	void sub_55120();
	void sub_553e0(int a1);
	void sub_55500();
};

#endif
