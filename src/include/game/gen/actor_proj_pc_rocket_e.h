// actor_proj_pc_rocket: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_PC_ROCKET_E_H
#define GAME_ACTOR_PROJ_PC_ROCKET_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_explo;
extern const char *classname_actor_proj_pc_rocket;

class boss_porkchopper_e;

class actor_proj_pc_rocket_e : public class_12da78 {	// size 0xc20
public:
	snd_element_t *field_bd4;	// 0xbd4
	double field_bd8;	// 0xbd8
	char unk_be0[8];
	double field_be8;	// 0xbe8
	char unk_bf0[32];
	int field_c10;	// 0xc10
	bool field_c14;	// 0xc14
	bool field_c15;	// 0xc15
	char unk_c16[1];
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
