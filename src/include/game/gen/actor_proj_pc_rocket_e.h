// actor_proj_pc_rocket: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_PC_ROCKET_E_H
#define GAME_ACTOR_PROJ_PC_ROCKET_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_explo;
extern const char *classname_actor_proj_pc_rocket;

class boss_porkchopper_e;
class jet_exhaust_e;

class actor_proj_pc_rocket_e : public class_12da78 {	// size 0xc20
public:
	snd_element_t *field_bd4;	// 0xbd4
	double explode_time;	// 0xbd8
	float rise_distance_squared;	// 0xbe0
	float fall_speed;	// 0xbe4
	double death_time;	// 0xbe8
	vec3_t fall_start;	// 0xbf0
	vec3_t launch_position;	// 0xbfc
	double fall_time;	// 0xc08
	jet_exhaust_e *exhaust;	// 0xc10
	bool hit;	// 0xc14
	bool falling;	// 0xc15, sub_4c3f0 was called
	bool hidden;	// 0xc16, between the climb and the fall
	bool last;	// 0xc17, drops ammunition
	boss_porkchopper_e *chopper;	// 0xc18
	char unk_c1c[4];
	actor_proj_pc_rocket_e();
	virtual ~actor_proj_pc_rocket_e();
	virtual const char *get_classname() { return classname_actor_proj_pc_rocket; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_136();	// slot 136
	void sub_4c250();
	void sub_4c3f0(vec3_t start, vec3_t target, float time, float speed);	// falls from above
};

#endif
