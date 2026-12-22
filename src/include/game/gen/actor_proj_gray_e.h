// actor_proj_gray: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_GRAY_E_H
#define GAME_ACTOR_PROJ_GRAY_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_gray;

class actor_proj_gray_e : public class_12da78 {	// size 0x10dc
public:
	char unk_bd4[1288];
	actor_proj_gray_e();
	virtual ~actor_proj_gray_e();
	virtual const char *get_classname() { return classname_actor_proj_gray; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_136();	// slot 136
	virtual void vf_137();	// slot 137
	void sub_414e0();
};

#endif
