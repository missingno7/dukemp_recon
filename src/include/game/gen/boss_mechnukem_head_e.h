// boss_mechnukem_head: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_MECHNUKEM_HEAD_E_H
#define GAME_BOSS_MECHNUKEM_HEAD_E_H
#include "game/gen/actor_mover_e.h"

class area_damage_e;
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
	char unk_f2c[32];
	int field_f4c;	// 0xf4c
	char unk_f50[316];
	int field_108c;	// 0x108c
	char unk_1090[176];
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
	virtual void vf_102(int a1, float a2, int a3, int a4, int a5);
	virtual int vf_103(int a1);
	virtual void vf_111();
	void sub_2cd0(int a1);
	void sub_31c0(int a1, const char *a2, int a3);
	void sub_32b0(int a1);
	void sub_4bf0(int a1);
	void sub_64c0(area_damage_e *a1, bool a2);
	static evalue_def_t evd_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_rotation; }
};

#endif
