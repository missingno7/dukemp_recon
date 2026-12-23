// actor_proj_bullet: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_BULLET_E_H
#define GAME_ACTOR_PROJ_BULLET_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_bullet;

struct bullet_hit_t {	// size 0xc
	entity_t *entity;	// 0x0
	colldesc_t *desc;	// 0x4
	float distance;	// 0x8, squared
};

// 0x3ad70, for qsort; monst_pigoid.cpp uses it too (0x25807): the module holds one copy, a static one in each file would stay twice. Name ours.
int compare_hits(const void *a, const void *b);

class actor_proj_bullet_e : public class_12da78 {	// size 0xd0c
public:
	unsigned long tracer_color;	// 0xbd4
	vec3_t tracer_offset;	// 0xbd8
	int decal_count;	// 0xbe4
	snd_element_t *sound;	// 0xbe8
	bool pending;	// 0xbec, the shot was not traced yet
	vec3_t start;	// 0xbf0
	vec3_t end;	// 0xbfc
	bool clip_to_frustum;	// 0xc08
	bullet_hit_t hits[3];	// 0xc0c, the nearest ones
	int hit_count;	// 0xc30
	bool tracer_changed;	// 0xc34
	bool tracer;	// 0xc35
	c_item_t *tracer_shader;	// 0xc38
	vec3_t tracer_vertices[6];	// 0xc3c
	vec2_t tracer_texcoords[6];	// 0xc84
	unsigned long tracer_colors[6];	// 0xcb4
	matrix_t tracer_matrix;	// 0xccc
	actor_proj_bullet_e();
	virtual ~actor_proj_bullet_e();
	virtual const char *get_classname() { return classname_actor_proj_bullet; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_131(const char *key, float value);
	virtual void vf_136();	// slot 136
	void trace();	// 0x3a9c0
	void hit(entity_t *entity, colldesc_t *desc);	// 0x3ad90
	void spawn_effects(colldesc_t *desc, vec3_t *pos);	// 0x3b070
	void place_decals(const vec3_t &from, const vec3_t &to, colldesc_t *desc);	// 0x3b680
};

#endif
