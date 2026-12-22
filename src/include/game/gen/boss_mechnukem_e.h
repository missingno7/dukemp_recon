// boss_mechnukem: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_MECHNUKEM_E_H
#define GAME_BOSS_MECHNUKEM_E_H
#include "game/gen/actor_mover_e.h"

extern const char *classname_actor_proj_mduke_ray;
extern const char *classname_boss_mechnukem;

class boss_mechnukem_e : public actor_mover_e {	// size 0xbbc
public:
	pin_t field_b1c;	// 0xb1c
	dstring_t final_track;	// 0xb84
	char unk_b88[4];
	entity_t *field_b8c;	// 0xb8c
	char unk_b90[8];
	skmod_anim_data_t *field_b98;	// 0xb98
	skmod_anim_data_t *field_b9c;	// 0xb9c
	char unk_ba0[20];
	int field_bb4;	// 0xbb4
	entity_t *field_bb8;	// 0xbb8
	boss_mechnukem_e();
	virtual ~boss_mechnukem_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_final_track; }
	virtual const char *get_classname() { return classname_boss_mechnukem; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_draw_3d(edit_draw_state_t, const vec3_t &, const vec3_t &);
	virtual const char *get_default_name() { return classname_boss_mechnukem; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void load_model();
	void sub_18d0();
	static evalue_def_t evd_rotation, evd_final_track;
	static evalue_def_t *last_evalue_def() { return &evd_final_track; }
};

#endif
