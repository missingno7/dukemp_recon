// actor_proj_pbomb: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_PBOMB_E_H
#define GAME_ACTOR_PROJ_PBOMB_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_explo;
extern const char *classname_actor_proj_pbomb;

class actor_proj_pbomb_e : public class_12da78 {	// size 0xc44
public:
	vec3_t bounce_velocity;	// 0xbd4
	bool bounced;	// 0xbe0
	vec3_t angles;	// 0xbe4
	vec3_t spin;	// 0xbf0
	bool field_bfc;	// 0xbfc
	vec3_t gravity_force;	// 0xc00
	bool field_c0c;	// 0xc0c
	bool landed;	// 0xc0d
	vec3_t probe;	// 0xc10
	float rest_yaw;	// 0xc1c
	vec3_t rest_rotation;	// 0xc20
	float field_c2c;	// 0xc2c
	float field_c30;	// 0xc30
	bool field_c34;	// 0xc34
	snd_element_t *field_c38;	// 0xc38
	actor_proj_pbomb_e *field_c3c;	// 0xc3c: next group of bombs
	int field_c40;	// 0xc40
	actor_proj_pbomb_e();
	virtual ~actor_proj_pbomb_e();
	virtual const char *get_classname() { return classname_actor_proj_pbomb; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_132();
	virtual void vf_134(const vec3_t &velocity);
	virtual void vf_136();	// slot 136
	void sub_4b220();
	void sub_4b8c0();
	bool find_plane(entity_t *entity, vec3_t *pos, vec4_t *plane, float *dist);	// 0x44670
};

#endif
