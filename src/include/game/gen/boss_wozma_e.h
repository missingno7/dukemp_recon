// boss_wozma: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_WOZMA_E_H
#define GAME_BOSS_WOZMA_E_H
#include "game/gen/actor_mover_e.h"

class actor_player_e;
extern const char *classname_boss_wozma;

class boss_wozma_e : public actor_mover_e {	// size 0xcac
public:
	char unk_b1c[28];
	float field_b38;	// 0xb38
	char unk_b3c[16];
	bool field_b4c;	// 0xb4c
	bool field_b4d;	// 0xb4d
	float field_b50;	// 0xb50
	float field_b54;	// 0xb54
	int field_b58;	// 0xb58
	actor_player_e *field_b5c;	// 0xb5c
	def_obj_t *field_b60;	// 0xb60
	pin_t awaken;	// 0xb64
	pin_t sky_box;	// 0xbcc
	pin_t dead;	// 0xc34
	char unk_c9c[8];
	snd_element_t *field_ca4;	// 0xca4
	char unk_ca8[4];
	boss_wozma_e();
	virtual ~boss_wozma_e();
	virtual const char *get_classname() { return classname_boss_wozma; }
	virtual const char *get_default_name() { return classname_boss_wozma; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual void load_model();
	void sub_17910();
};

#endif
