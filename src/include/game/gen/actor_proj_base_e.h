// actor_proj_base: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_BASE_E_H
#define GAME_ACTOR_PROJ_BASE_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_base;

class actor_proj_base_e : public class_12da78 {	// size 0xdfc
public:
	int state;	// 0xbd4, 0 flying, 1 exploding, 2 done
	vec3_t rotation;	// 0xbd8
	char unk_be4[4];
	proj_sprite_t explosion;	// 0xbe8
	proj_sprite_t bolt;	// 0xcf0
	float lifetime;	// 0xdf8
	actor_proj_base_e();
	virtual ~actor_proj_base_e();
	virtual const char *get_classname() { return classname_actor_proj_base; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_131(const char *key, float value);
	virtual void vf_136();	// slot 136
	void draw_bolt();
	void draw_explosion();
};

#endif
