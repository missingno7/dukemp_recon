// actor_proj_fm_bolt: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_FM_BOLT_E_H
#define GAME_ACTOR_PROJ_FM_BOLT_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_fm_bolt;

class actor_proj_fm_bolt_e : public class_12da78 {	// size 0x1408
public:
	char unk_bd4[1824];
	float radius;	// 0x12f4
	bool field_12f8;	// 0x12f8
	float target_time;	// 0x12fc
	float spark_time;	// 0x1300
	char unk_1304[260];
	actor_proj_fm_bolt_e();
	virtual ~actor_proj_fm_bolt_e();
	virtual const char *get_classname() { return classname_actor_proj_fm_bolt; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	void sub_3c8c0(const vec3_t *a1);
	void sub_3c960(const vec3_t *a1);
};

#endif
