// roach_pod: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ROACH_POD_E_H
#define GAME_ROACH_POD_E_H
#include "game/gen/actor_model_e.h"

extern const char *classname_actor_gibs;
extern const char *classname_roach_pod;
extern const char *classname_spawner_entity;

class roach_pod_e : public actor_model_e {	// size 0xc5c
public:
	pin_t field_b00;	// 0xb00
	pin_t field_b68;	// 0xb68
	pin_t field_bd0;	// 0xbd0
	float field_c38;	// 0xc38
	skmod_anim_data_t *field_c3c;	// 0xc3c
	skmod_anim_data_t *field_c40;	// 0xc40
	skmod_anim_t *field_c44;	// 0xc44
	bool field_c48;	// 0xc48
	float field_c4c;	// 0xc4c
	int field_c50;	// 0xc50
	int field_c54;	// 0xc54
	int field_c58;	// 0xc58
	roach_pod_e();
	virtual ~roach_pod_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_rotation; }
	virtual const char *get_classname() { return classname_roach_pod; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_roach_pod; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void vf_106(unsigned char a1);
	void sub_72570();
	void sub_727e0();
	void sub_728b0();
	void sub_72950(int a1, float a2, int a3, int a4);
	static evalue_def_t evd_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_rotation; }
};

#endif
