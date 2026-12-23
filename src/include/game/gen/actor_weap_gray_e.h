// actor_weap_gray: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_GRAY_E_H
#define GAME_ACTOR_WEAP_GRAY_E_H
#include "game/gen/class_131598.h"

extern const char *classname_actor_weap_gray;

class actor_weap_gray_e : public class_131598 {	// size 0xcc0
public:
	char unk_be4[20];
	int field_bf8;	// 0xbf8
	int field_bfc;	// 0xbfc
	int field_c00;	// 0xc00
	char unk_c04[116];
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
	bool field_cac;	// 0xcac
	char unk_cad[11];
	bool field_cb8;	// 0xcb8
	bool field_cb9;	// 0xcb9
	int field_cbc;	// 0xcbc
	actor_weap_gray_e();
	virtual ~actor_weap_gray_e();
	virtual const char *get_classname() { return classname_actor_weap_gray; }
	virtual const char *get_default_name() { return classname_actor_weap_gray; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void sub_55fb0();
	void sub_56080();
	void sub_561e0();
	void sub_56cd0();
};

#endif
