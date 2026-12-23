// boss_mechnukem: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_MECHNUKEM_E_H
#define GAME_BOSS_MECHNUKEM_E_H
#include "game/gen/actor_mover_e.h"

class actor_proj_mduke_ray_e;
class utility_track_e;

extern const char *classname_actor_proj_mduke_ray;
extern const char *classname_boss_mechnukem;

class boss_mechnukem_e : public actor_mover_e {	// size 0xbbc
public:
	pin_t start_final_trans;	// 0xb1c
	dstring_t final_track;	// 0xb84
	def_obj_t *def;	// 0xb88
	utility_track_e *track;	// 0xb8c, named by `final_track'
	skmod_anim_t *attack_anim;	// 0xb90
	skmod_anim_t *idle_anim;	// 0xb94
	skmod_anim_data_t *attack_data;	// 0xb98
	skmod_anim_data_t *idle_data;	// 0xb9c
	float track_start;	// 0xba0
	bool arrived;	// 0xba4
	int track_point;	// 0xba8
	float track_time;	// 0xbac
	int track_step;	// 0xbb0
	int hand_part;	// 0xbb4
	actor_proj_mduke_ray_e *ray;	// 0xbb8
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
	void start_idle();	// 0x1790
	void start_attack();	// 0x1800
	bool attack_finished();	// 0x1870
	void update_ray();	// 0x18d0
	static evalue_def_t evd_rotation, evd_final_track;
	static evalue_def_t *last_evalue_def() { return &evd_final_track; }
};

#endif
