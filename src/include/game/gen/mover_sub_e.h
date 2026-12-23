// mover_sub: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MOVER_SUB_E_H
#define GAME_MOVER_SUB_E_H
#include "game/gen/mover_adv_e.h"

extern const char *classname_mover_sub;

class mover_sub_e : public mover_adv_e {	// size 0xfa8
public:
	dstring_t parent;	// 0xf94
	int type;	// 0xf98
	bool play_way_sounds;	// 0xf9c
	bool precede;	// 0xf9d
	float field_fa0;	// 0xfa0
	bool field_fa4;	// 0xfa4
	bool field_fa5;	// 0xfa5
	bool field_fa6;	// 0xfa6
	mover_sub_e();
	virtual ~mover_sub_e();
	virtual const char *get_classname() { return classname_mover_sub; }
	virtual bool edit_evalue_valid(evalue_def_t *);
	virtual const char *get_default_name() { return classname_mover_sub; }
	virtual void pre_init();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_108();
	virtual bool vf_110();
	virtual void vf_118(int point);
	virtual void vf_121(object_e *object);	// slot 121
	virtual float vf_122();	// slot 122
	virtual evalue_def_t *get_evalue_root() { return &evd_when_blocked; }
	static evalue_def_t evd_parent, evd_type, evd_play_way_sounds, evd_precede, evd_stop_sound, evd_run_sound, evd_start_sound, evd_min_dist, evd_max_dist, evd_always_collide, evd_no_grab, evd_damage, evd_damage_type, evd_when_blocked;
	static evalue_def_t *last_evalue_def() { return &evd_when_blocked; }
};

#endif
