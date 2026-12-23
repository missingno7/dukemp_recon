// obstacle: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_OBSTACLE_E_H
#define GAME_OBSTACLE_E_H
#include "game/gen/model_e.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;
extern const char *classname_obstacle;

class utility_track_e;
class obstacle_mgr_e;

class obstacle_e : public model_e {	// size 0x15cc
public:
	char manager_name[1024];	// 0xd58
	char debris_name[1024];	// 0x1158
	float speed;	// 0x1558
	char sound[64];	// 0x155c
	int damage_;	// 0x159c
	int health;	// 0x15a0
	utility_track_e *track;	// 0x15a4
	obstacle_mgr_e *manager;	// 0x15a8
	snd_element_t *field_15ac;	// 0x15ac
	int field_15b0;	// 0x15b0
	int field_15b4;	// 0x15b4
	float field_15b8;	// 0x15b8
	vec3_t field_15bc;	// 0x15bc
	bool field_15c8;	// 0x15c8
	obstacle_e();
	virtual ~obstacle_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_speed; }
	virtual const char *get_classname() { return classname_obstacle; }
	virtual const char *get_default_name() { return classname_obstacle; }
	virtual void c_handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual void vf_129();	// slot 129
	static evalue_def_t evd_manager_name, evd_debris_name, evd_damage, evd_health, evd_sound, evd_speed;
	static evalue_def_t *last_evalue_def() { return &evd_speed; }
};

#endif
