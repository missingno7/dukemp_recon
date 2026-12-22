// actor_proj_smech_r: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_SMECH_R_E_H
#define GAME_ACTOR_PROJ_SMECH_R_E_H
#include "game/gen/actor_proj_prpg_e.h"

extern const char *classname_actor_proj_smech_r;

class actor_proj_smech_r_e : public actor_proj_prpg_e {	// size 0xc30
public:
	char unk_c08[12];
	float field_c14;	// 0xc14
	float field_c18;	// 0xc18
	float field_c1c;	// 0xc1c
	float field_c20;	// 0xc20
	float field_c24;	// 0xc24
	float field_c28;	// 0xc28
	snd_element_t *field_c2c;	// 0xc2c
	actor_proj_smech_r_e();
	virtual ~actor_proj_smech_r_e();
	virtual const char *get_classname() { return classname_actor_proj_smech_r; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void apply_acceleration(const vec3_t &a1);
};

#endif
