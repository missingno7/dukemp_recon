// boss_queenroach: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_QUEENROACH_E_H
#define GAME_BOSS_QUEENROACH_E_H
#include "game/gen/actor_mover_e.h"

extern const char *classname_boss_queenroach;

class boss_queenroach_e : public actor_mover_e {	// size 0x1a50
public:
	char unk_b1c[12];
	skmod_model_t *field_b28;	// 0xb28
	skmod_anim_t *field_b2c;	// 0xb2c
	bool field_b30;	// 0xb30
	char unk_b31[7];
	skmod_anim_data_t *field_b38;	// 0xb38
	float field_b3c;	// 0xb3c
	char unk_b40[4];
	float field_b44;	// 0xb44
	float field_b48;	// 0xb48
	float field_b4c;	// 0xb4c
	float field_b50;	// 0xb50
	float field_b54;	// 0xb54
	int field_b58;	// 0xb58
	int field_b5c;	// 0xb5c
	char unk_b60[136];
	skmod_model_t *field_be8;	// 0xbe8
	skmod_anim_t *field_bec;	// 0xbec
	bool field_bf0;	// 0xbf0
	char unk_bf1[1143];
	skmod_model_t *field_1068;	// 0x1068
	skmod_anim_t *field_106c;	// 0x106c
	bool field_1070;	// 0x1070
	char unk_1071[567];
	skmod_model_t *field_12a8;	// 0x12a8
	skmod_anim_t *field_12ac;	// 0x12ac
	bool field_12b0;	// 0x12b0
	char unk_12b1[375];
	skmod_model_t *field_1428;	// 0x1428
	skmod_anim_t *field_142c;	// 0x142c
	bool field_1430;	// 0x1430
	char unk_1431[375];
	skmod_model_t *field_15a8;	// 0x15a8
	skmod_anim_t *field_15ac;	// 0x15ac
	bool field_15b0;	// 0x15b0
	char unk_15b1[7];
	skmod_anim_data_t *field_15b8;	// 0x15b8
	float field_15bc;	// 0x15bc
	char unk_15c0[4];
	float field_15c4;	// 0x15c4
	float field_15c8;	// 0x15c8
	float field_15cc;	// 0x15cc
	float field_15d0;	// 0x15d0
	float field_15d4;	// 0x15d4
	int field_15d8;	// 0x15d8
	int field_15dc;	// 0x15dc
	char unk_15e0[219];
	bool field_16bb;	// 0x16bb
	char unk_16bc[16];
	int field_16cc;	// 0x16cc
	char unk_16d0[108];
	int field_173c;	// 0x173c
	char unk_1740[232];
	int field_1828;	// 0x1828
	int field_182c;	// 0x182c
	int field_1830;	// 0x1830
	char unk_1834[540];
	boss_queenroach_e();
	virtual ~boss_queenroach_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_rotation; }
	virtual const char *get_classname() { return classname_boss_queenroach; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_boss_queenroach; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void vf_94(int a1, int a2);
	virtual void vf_95();
	virtual void vf_96();
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void load_model();
	virtual void vf_131(int a1, int a2);	// slot 131
	void sub_da60(int a1);
	void sub_167a0(int a1, char *a2);
	static evalue_def_t evd_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_rotation; }
};

#endif
