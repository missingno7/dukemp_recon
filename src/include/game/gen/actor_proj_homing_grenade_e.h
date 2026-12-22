// actor_proj_homing_grenade: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_HOMING_GRENADE_E_H
#define GAME_ACTOR_PROJ_HOMING_GRENADE_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_homing_grenade;

class actor_proj_homing_grenade_e : public class_12da78 {	// size 0xc54
public:
	int field_bd4;	// 0xbd4
	float field_bd8;	// 0xbd8
	int field_bdc;	// 0xbdc
	int field_be0;	// 0xbe0
	int field_be4;	// 0xbe4
	char unk_be8[12];
	bool field_bf4;	// 0xbf4
	char unk_bf5[15];
	bool field_c04;	// 0xc04
	int field_c08;	// 0xc08
	int field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	bool field_c14;	// 0xc14
	float field_c18;	// 0xc18
	float field_c1c;	// 0xc1c
	float field_c20;	// 0xc20
	float field_c24;	// 0xc24
	float field_c28;	// 0xc28
	char unk_c2c[4];
	int field_c30;	// 0xc30
	float field_c34;	// 0xc34
	int field_c38;	// 0xc38
	bool field_c3c;	// 0xc3c
	snd_element_t *field_c40;	// 0xc40
	snd_element_t *field_c44;	// 0xc44
	dstring_t field_c48;	// 0xc48
	float field_c4c;	// 0xc4c
	float field_c50;	// 0xc50
	actor_proj_homing_grenade_e();
	virtual ~actor_proj_homing_grenade_e();
	virtual const char *get_classname() { return classname_actor_proj_homing_grenade; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual void vf_132();
	virtual void vf_134(const vec3_t &a1);
	virtual void vf_136(int a1);	// slot 136
	virtual void vf_137();	// slot 137
};

#endif
