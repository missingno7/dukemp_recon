// actor_proj_mduke_ray: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_MDUKE_RAY_E_H
#define GAME_ACTOR_PROJ_MDUKE_RAY_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_mduke_ray;

class actor_proj_mduke_ray_e : public class_12da78 {	// size 0xeb0
public:
	bool field_bd4;	// 0xbd4
	char unk_bd5[127];
	float field_c54;	// 0xc54
	char unk_c58[8];
	c_item_t *field_c60;	// 0xc60
	float field_c64;	// 0xc64
	float field_c68;	// 0xc68
	int field_c6c;	// 0xc6c
	float field_c70;	// 0xc70
	float field_c74;	// 0xc74
	int field_c78;	// 0xc78
	float field_c7c;	// 0xc7c
	float field_c80;	// 0xc80
	int field_c84;	// 0xc84
	float field_c88;	// 0xc88
	float field_c8c;	// 0xc8c
	int field_c90;	// 0xc90
	float field_c94;	// 0xc94
	float field_c98;	// 0xc98
	int field_c9c;	// 0xc9c
	float field_ca0;	// 0xca0
	float field_ca4;	// 0xca4
	int field_ca8;	// 0xca8
	int field_cac;	// 0xcac
	int field_cb0;	// 0xcb0
	float field_cb4;	// 0xcb4
	int field_cb8;	// 0xcb8
	int field_cbc;	// 0xcbc
	float field_cc0;	// 0xcc0
	float field_cc4;	// 0xcc4
	int field_cc8;	// 0xcc8
	float field_ccc;	// 0xccc
	float field_cd0;	// 0xcd0
	int field_cd4;	// 0xcd4
	float field_cd8;	// 0xcd8
	bool field_cdc;	// 0xcdc
	char unk_cdd[459];
	snd_element_t *field_ea8;	// 0xea8
	snd_element_t *field_eac;	// 0xeac
	actor_proj_mduke_ray_e();
	virtual ~actor_proj_mduke_ray_e();
	virtual const char *get_classname() { return classname_actor_proj_mduke_ray; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_136();	// slot 136
	void sub_49650();
	void sub_498d0();
	void sub_4a240(int a1);
};

#endif
