// roach_pod: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ROACH_POD_E_H
#define GAME_ROACH_POD_E_H
#include "game/gen/actor_model_e.h"

extern const char *classname_actor_gibs;
extern const char *classname_roach_pod;
extern const char *classname_spawner_entity;

class spawner_entity_e;

class roach_pod_e : public actor_model_e {	// size 0xc5c
public:
	pin_t hatch;	// 0xb00
	pin_t hatched;	// 0xb68
	pin_t gibbed;	// 0xbd0
	float field_c38;	// 0xc38
	skmod_anim_data_t *hatched_data;	// 0xc3c
	skmod_anim_data_t *hatch_data;	// 0xc40
	skmod_anim_t *hatched_anim;	// 0xc44
	bool is_hatched;	// 0xc48
	float health;	// 0xc4c
	int spawner_uid;	// 0xc50
	spawner_entity_e *spawner;	// 0xc54
	int field_c58;	// 0xc58
	roach_pod_e();
	virtual ~roach_pod_e();
	virtual const char *get_classname() { return classname_roach_pod; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_roach_pod; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void vf_106(unsigned char message);
	void sub_72570();
	void sub_727e0();
	void sub_728b0();
	void sub_72950(vec3_t position, bool large);
	virtual evalue_def_t *get_evalue_root() { return &evd_rotation; }
	static evalue_def_t evd_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_rotation; }
};

#endif
