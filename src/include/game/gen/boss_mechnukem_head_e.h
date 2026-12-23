// boss_mechnukem_head: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_MECHNUKEM_HEAD_E_H
#define GAME_BOSS_MECHNUKEM_HEAD_E_H
#include "game/gen/actor_mover_e.h"
#include "game/electric_finger.h"

class area_damage_e;
class mover_elect_e;

extern const char *classname_boss_mechnukem_head;

class boss_mechnukem_head_e : public actor_mover_e {	// size 0x1140
public:
	pin_t field_b1c;	// 0xb1c
	pin_t field_b84;	// 0xb84
	pin_t field_bec;	// 0xbec
	pin_t field_c54;	// 0xc54
	pin_t field_cbc;	// 0xcbc
	pin_t field_d24;	// 0xd24
	pin_t field_d8c;	// 0xd8c
	pin_t field_df4;	// 0xdf4
	pin_t field_e5c;	// 0xe5c
	pin_t field_ec4;	// 0xec4
	int field_f2c;	// 0xf2c
	actor_model_e *field_f30;	// 0xf30
	electric_finger_t *field_f34;	// 0xf34
	char unk_f38[20];
	int field_f4c;	// 0xf4c
	char unk_f50[8];
	mover_elect_e *field_f58;	// 0xf58, platform that it stands on
	char unk_f5c[260];
	float field_1060;	// 0x1060
	vptrlist_t field_1064;	// 0x1064
	snd_element_t *field_1078[4];	// 0x1078
	snd_element_t *field_1088;	// 0x1088
	int field_108c;	// 0x108c
	float health;	// 0x1090
	char unk_1094[44];
	int field_10c0;	// 0x10c0
	float field_10c4;	// 0x10c4
	float field_10c8;	// 0x10c8
	vec3_t field_10cc;	// 0x10cc
	char unk_10d8[33];
	bool field_10f9;	// 0x10f9
	skmod_model_t *field_10fc;	// 0x10fc
	skmod_anim_data_t *field_1100;	// 0x1100
	skmod_anim_data_t *field_1104;	// 0x1104
	int field_1108;	// 0x1108
	skmod_anim_t *field_110c;	// 0x110c
	snd_element_t *field_1110;	// 0x1110
	snd_element_t **field_1114;	// 0x1114, two
	skmod_anim_data_t **field_1118;	// 0x1118, six
	skmod_anim_t *field_111c[2];	// 0x111c
	int field_1124;	// 0x1124
	entity_base_t *field_1128;	// 0x1128
	int field_112c;	// 0x112c
	int field_1130;	// 0x1130
	float field_1134;	// 0x1134
	float field_1138;	// 0x1138
	float field_113c;	// 0x113c
	boss_mechnukem_head_e();
	virtual ~boss_mechnukem_head_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_rotation; }
	virtual const char *get_classname() { return classname_boss_mechnukem_head; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_draw_3d(edit_draw_state_t, const vec3_t &, const vec3_t &);
	virtual const char *get_default_name() { return classname_boss_mechnukem_head; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void update_local_transforms();
	virtual void touch(colldesc_t *);
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void load_model();
	void sub_2cd0(int a1);
	void sub_31c0(int a1, const char *a2, int a3);
	void sub_32b0(int a1);
	vec3_t sub_4bf0();
	void sub_6460();
	void sub_64f0(int a1, int a2, bool a3);
	void sub_64c0(area_damage_e *a1, bool a2);
	void sub_4a80(mover_elect_e *platform);	// 0x4a80
	static evalue_def_t evd_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_rotation; }
};

#endif
