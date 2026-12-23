// mover_adv: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MOVER_ADV_E_H
#define GAME_MOVER_ADV_E_H
#include "game/gen/mover_e.h"

extern const char *classname_mover_adv;

class mover_adv_e : public mover_e {	// size 0xf94
public:
	snd_element_t *run_element;	// 0xea0
	snd_element_t *start_element;	// 0xea4
	snd_element_t *stop_element;	// 0xea8
	snd_element_t **way_elements;	// 0xeac, one for every point
	int damage_;	// 0xeb0
	int damage_type;	// 0xeb4
	int when_blocked;	// 0xeb8
	float min_dist;	// 0xebc
	float max_dist;	// 0xec0
	bool always_collide;	// 0xec4
	bool no_grab;	// 0xec5
	char (*way_sound)[64];	// 0xec8
	int way_sound_count;	// 0xecc
	char run_sound[64];	// 0xed0
	char start_sound[64];	// 0xf10
	char stop_sound[64];	// 0xf50
	float touch_time;	// 0xf90
	mover_adv_e();
	virtual ~mover_adv_e();
	virtual const char *get_classname() { return classname_mover_adv; }
	virtual bool edit_evalue_valid(evalue_def_t *);
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual const char *get_default_name() { return classname_mover_adv; }
	virtual void handler();
	virtual void pre_init();
	virtual void pre_destroy();
	virtual void draw(const vec3_t &);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_116();
	virtual void vf_118(int point);
	void update_sound(snd_element_t **element, int point);	// 0xbe5d0
	virtual evalue_def_t *get_evalue_root() { return &evd_path_struct; }
	static evalue_def_t evd_stop_sound, evd_run_sound, evd_start_sound, evd_min_dist, evd_max_dist, evd_always_collide, evd_no_grab, evd_damage, evd_damage_type, evd_when_blocked, evd_way_sound, evd_path_struct;
	static evalue_def_t *last_evalue_def() { return &evd_path_struct; }
};

#endif
