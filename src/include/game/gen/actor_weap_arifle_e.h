// actor_weap_arifle: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_WEAP_ARIFLE_E_H
#define GAME_ACTOR_WEAP_ARIFLE_E_H
#include "game/gen/class_131598.h"

extern const char *classname_actor_weap_arifle;

class actor_weap_arifle_e : public class_131598 {	// size 0xd78
public:
	char unk_be4[16];
	float field_bf4;	// 0xbf4
	char unk_bf8[8];
	snd_element_t *field_c00;	// 0xc00
	snd_element_t *field_c04;	// 0xc04
	int field_c08;	// 0xc08
	char unk_c0c[12];
	bool field_c18;	// 0xc18
	char unk_c19[7];
	float field_c20;	// 0xc20
	int field_c24;	// 0xc24
	char unk_c28[4];
	int field_c2c;	// 0xc2c
	char unk_c30[248];
	float field_d28;	// 0xd28
	char unk_d2c[12];
	int field_d38;	// 0xd38
	char unk_d3c[4];
	int field_d40;	// 0xd40
	char unk_d44[4];
	int field_d48;	// 0xd48
	char unk_d4c[20];
	int field_d60;	// 0xd60
	char unk_d64[4];
	double field_d68;	// 0xd68
	char unk_d70[8];
	actor_weap_arifle_e();
	virtual ~actor_weap_arifle_e();
	virtual const char *get_classname() { return classname_actor_weap_arifle; }
	virtual const char *get_default_name() { return classname_actor_weap_arifle; }
	virtual void c_handler();
	virtual void init();
	virtual void post_init();
	virtual void pre_destroy();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	virtual void vf_146(int a1, int a2);	// slot 146
	void sub_52370();
	void sub_52440();
	void sub_52740();
	void sub_52800();
	void sub_52bf0(int a1);
	void sub_53300();
	void sub_53570();
};

#endif
