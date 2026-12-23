// actor_proj_laser_bolt: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_LASER_BOLT_E_H
#define GAME_ACTOR_PROJ_LASER_BOLT_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_laser_bolt;

class actor_proj_laser_bolt_e : public class_12da78 {	// size 0xddc
public:
	int field_bd4;	// 0xbd4
	float field_bd8;	// 0xbd8
	int field_bdc;	// 0xbdc
	int field_be0;	// 0xbe0
	float field_be4;	// 0xbe4
	float field_be8;	// 0xbe8
	int field_bec;	// 0xbec
	float field_bf0;	// 0xbf0
	int field_bf4;	// 0xbf4
	int field_bf8;	// 0xbf8
	float field_bfc;	// 0xbfc
	float field_c00;	// 0xc00
	int field_c04;	// 0xc04
	float field_c08;	// 0xc08
	float field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	float field_c14;	// 0xc14
	int field_c18;	// 0xc18
	int field_c1c;	// 0xc1c
	int field_c20;	// 0xc20
	float field_c24;	// 0xc24
	int field_c28;	// 0xc28
	int field_c2c;	// 0xc2c
	float field_c30;	// 0xc30
	float field_c34;	// 0xc34
	int field_c38;	// 0xc38
	float field_c3c;	// 0xc3c
	float field_c40;	// 0xc40
	int field_c44;	// 0xc44
	float field_c48;	// 0xc48
	int field_c4c;	// 0xc4c
	int field_c50;	// 0xc50
	int field_c54;	// 0xc54
	int field_c58;	// 0xc58
	int field_c5c;	// 0xc5c
	int field_c60;	// 0xc60
	c_item_t *field_c64;	// 0xc64
	float field_c68;	// 0xc68
	float field_c6c;	// 0xc6c
	float field_c70;	// 0xc70
	int field_c74;	// 0xc74
	float field_c78;	// 0xc78
	float field_c7c;	// 0xc7c
	float field_c80;	// 0xc80
	float field_c84;	// 0xc84
	float field_c88;	// 0xc88
	float field_c8c;	// 0xc8c
	char unk_c90[24];
	bool field_ca8;	// 0xca8
	snd_element_t *field_cac;	// 0xcac
	float field_cb0;	// 0xcb0
	float field_cb4;	// 0xcb4
	int field_cb8;	// 0xcb8
	float field_cbc;	// 0xcbc
	float field_cc0;	// 0xcc0
	int field_cc4;	// 0xcc4
	float field_cc8;	// 0xcc8
	float field_ccc;	// 0xccc
	int field_cd0;	// 0xcd0
	float field_cd4;	// 0xcd4
	float field_cd8;	// 0xcd8
	int field_cdc;	// 0xcdc
	float field_ce0;	// 0xce0
	float field_ce4;	// 0xce4
	int field_ce8;	// 0xce8
	float field_cec;	// 0xcec
	float field_cf0;	// 0xcf0
	int field_cf4;	// 0xcf4
	float field_cf8;	// 0xcf8
	float field_cfc;	// 0xcfc
	int field_d00;	// 0xd00
	float field_d04;	// 0xd04
	float field_d08;	// 0xd08
	int field_d0c;	// 0xd0c
	float field_d10;	// 0xd10
	float field_d14;	// 0xd14
	int field_d18;	// 0xd18
	float field_d1c;	// 0xd1c
	float field_d20;	// 0xd20
	int field_d24;	// 0xd24
	float field_d28;	// 0xd28
	float field_d2c;	// 0xd2c
	int field_d30;	// 0xd30
	float field_d34;	// 0xd34
	float field_d38;	// 0xd38
	int field_d3c;	// 0xd3c
	int field_d40;	// 0xd40
	int field_d44;	// 0xd44
	float field_d48;	// 0xd48
	int field_d4c;	// 0xd4c
	int field_d50;	// 0xd50
	float field_d54;	// 0xd54
	float field_d58;	// 0xd58
	int field_d5c;	// 0xd5c
	float field_d60;	// 0xd60
	float field_d64;	// 0xd64
	int field_d68;	// 0xd68
	float field_d6c;	// 0xd6c
	int field_d70;	// 0xd70
	int field_d74;	// 0xd74
	int field_d78;	// 0xd78
	int field_d7c;	// 0xd7c
	int field_d80;	// 0xd80
	int field_d84;	// 0xd84
	c_item_t *field_d88;	// 0xd88
	int field_d8c;	// 0xd8c
	int field_d90;	// 0xd90
	int field_d94;	// 0xd94
	float field_d98;	// 0xd98
	char unk_d9c[8];
	float field_da4;	// 0xda4
	char unk_da8[8];
	bool field_db0;	// 0xdb0
	char unk_db1[27];
	int field_dcc;	// 0xdcc
	char unk_dd0[12];
	actor_proj_laser_bolt_e();
	virtual ~actor_proj_laser_bolt_e();
	virtual const char *get_classname() { return classname_actor_proj_laser_bolt; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_131(const char *key, float value);
	virtual void vf_136();	// slot 136
	void sub_48850(void *a1, void *a2);
	void sub_48a40();
	void sub_48b70();
};

#endif
