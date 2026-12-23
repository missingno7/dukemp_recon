// actor_proj_hover_grenade: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_HOVER_GRENADE_E_H
#define GAME_ACTOR_PROJ_HOVER_GRENADE_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_explo;
extern const char *classname_actor_proj_hover_grenade;

class actor_proj_hover_grenade_e : public class_12da78 {	// size 0xc50
public:
	// all names ours; the common part is the same as in actor_proj_incend_grenade_e
	int state;	// 0xbd4, 0 flying, 1 spin, 2 rise, 3 shoot, 4 explode
	float explode_time;	// 0xbd8, end of the state
	vec3_t burn_point;	// 0xbdc
	vec3_t bounce_velocity;	// 0xbe8
	bool bounced;	// 0xbf4
	vec3_t hit_velocity;	// 0xbf8
	bool resting;	// 0xc04, lies on something: the spin ends in a level position
	vec3_t rest_rotation;	// 0xc08, of the ground
	bool falling;	// 0xc14, gravity acts in the next frame
	float bounce_fast;	// 0xc18, part of the speed that is left
	float bounce_slow;	// 0xc1c
	vec3_t spin;	// 0xc20
	float yaw;	// 0xc2c
	vec3_t spin_speed;	// 0xc30, degrees per second
	bool triggered;	// 0xc3c
	snd_element_t *bounce_sound;	// 0xc40
	snd_element_t *spin_sound;	// 0xc44
	snd_element_t *shoot_sound;	// 0xc48
	float fuse_time;	// 0xc4c, end of the flight
	actor_proj_hover_grenade_e();
	virtual ~actor_proj_hover_grenade_e();
	virtual const char *get_classname() { return classname_actor_proj_hover_grenade; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual void vf_132();
	virtual void vf_134(const vec3_t &velocity);
	virtual void vf_136(int amount);	// slot 136
	virtual void vf_137();	// slot 137
	void set_spin();	// 0x44420, name ours
	bool find_plane(entity_t *entity, vec3_t *pos, vec4_t *plane, float *dist);	// 0x460d0, name ours
};

#endif
