// actor_proj_incend_grenade: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_INCEND_GRENADE_E_H
#define GAME_ACTOR_PROJ_INCEND_GRENADE_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_incend_grenade;

class actor_proj_incend_grenade_e : public class_12da78 {	// size 0xc54
public:
	int state;	// 0xbd4, 0 flying, 1 explode, 2 exploded
	int field_bd8;	// 0xbd8
	vec3_t burn_point;	// 0xbdc
	vec3_t bounce_velocity;	// 0xbe8
	bool bounced;	// 0xbf4
	vec3_t hit_velocity;	// 0xbf8
	bool resting;	// 0xc04
	vec3_t rest_rotation;	// 0xc08
	bool falling;	// 0xc14
	float bounce_fast;	// 0xc18
	float bounce_slow;	// 0xc1c
	vec3_t spin;	// 0xc20
	float yaw;	// 0xc2c
	vec3_t spin_speed;	// 0xc30
	snd_element_t *bounce_sound;	// 0xc3c
	snd_element_t *explode_sound;	// 0xc40
	float explode_time;	// 0xc44
	vec3_t first_velocity;	// 0xc48, direction of the throw
	actor_proj_incend_grenade_e();
	virtual ~actor_proj_incend_grenade_e();
	virtual const char *get_classname() { return classname_actor_proj_incend_grenade; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_134(const vec3_t &velocity);
	virtual void vf_136(int amount);	// slot 136
	virtual void vf_137();	// slot 137
	void set_spin();	// 0x44420
	bool find_plane(entity_t *entity, vec3_t *pos, vec4_t *plane, float *dist);	// 0x44670
};

#endif
