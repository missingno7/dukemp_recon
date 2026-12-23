// actor_weap_prpg: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_PRPG_E_H
#define GAME_ACTOR_WEAP_PRPG_E_H
#include "game/gen/class_131108.h"

extern const char *classname_actor_weap_prpg;

class actor_weap_prpg_e : public class_131108 {	// size 0x4944
public:
	char unk_bcc[20];
	int field_be0;	// 0xbe0
	char unk_be4[4];
	int field_be8;	// 0xbe8
	char unk_bec[4];
	int field_bf0;	// 0xbf0
	char unk_bf4[8];
	int field_bfc;	// 0xbfc
	bool field_c00;	// 0xc00
	char unk_c01[15683];
	actor_weap_prpg_e();
	virtual ~actor_weap_prpg_e();
	virtual const char *get_classname() { return classname_actor_weap_prpg; }
	virtual const char *get_default_name() { return classname_actor_weap_prpg; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_131(int a1);
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void sub_5a110();
	void sub_5a1e0();
	void sub_5a4f0();
	void sub_5a940();
	void sub_5add0();
};

#endif
