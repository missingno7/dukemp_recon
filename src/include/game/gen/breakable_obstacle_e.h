// breakable_obstacle: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BREAKABLE_OBSTACLE_E_H
#define GAME_BREAKABLE_OBSTACLE_E_H
#include "game/gen/breakable_adv_e.h"

extern const char *classname_actor_explo;
extern const char *classname_breakable_obstacle;

class breakable_obstacle_e : public breakable_adv_e {	// size 0x110c
public:
	char manager_name[1024];	// 0xc8c
	bool break_on_touch;	// 0x108c
	float speed;	// 0x1090
	char sound[64];	// 0x1094
	int damage_;	// 0x10d4
	float respawn_time;	// 0x10d8
	char unk_10dc[4];
	bool field_10e0;	// 0x10e0
	int field_10e4;	// 0x10e4
	int field_10e8;	// 0x10e8
	snd_element_t *field_10ec;	// 0x10ec
	int field_10f0;	// 0x10f0
	int field_10f4;	// 0x10f4
	int field_10f8;	// 0x10f8
	int field_10fc;	// 0x10fc
	int field_1100;	// 0x1100
	int field_1104;	// 0x1104
	char unk_1108[4];
	breakable_obstacle_e();
	virtual ~breakable_obstacle_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_respawn_time; }
	virtual const char *get_classname() { return classname_breakable_obstacle; }
	virtual const char *get_default_name() { return classname_breakable_obstacle; }
	virtual void handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void damage(object_e *, float);
	virtual void vf_111();
	static evalue_def_t evd_manager_name, evd_break_on_touch, evd_damage, evd_sound, evd_speed, evd_respawn_time;
	static evalue_def_t *last_evalue_def() { return &evd_respawn_time; }
};

#endif
