// rope: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ROPE_E_H
#define GAME_ROPE_E_H
#include "game/game.h"

extern const char *classname_rope;

class rope_e : public object_e {	// size 0xad0
public:
	int lock_type;	// 0xa14
	char target[32];	// 0xa18
	vec3_t target_offset;	// 0xa38
	char shader[64];	// 0xa44
	float width;	// 0xa84
	vec3_t curve;	// 0xa88
	vec3_t curve_target;	// 0xa94
	int resolution;	// 0xaa0
	entity_t *target_entity;	// 0xaa4: names from here on ours
	vec3_t *points;	// 0xaa8
	unsigned short *indices;	// 0xaac
	vec2_t *texcoords;	// 0xab0
	vec3_t curve_dir;	// 0xab4: curve relative to the place of the rope
	vec3_t curve_target_dir;	// 0xac0
	c_item_t *material;	// 0xacc
	rope_e();
	virtual ~rope_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_resolution; }
	virtual const char *get_classname() { return classname_rope; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual const char *get_default_name() { return classname_rope; }
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	static evalue_def_t evd_target, evd_target_offset, evd_shader, evd_width, evd_lock_type, evd_curve, evd_curve_target, evd_resolution;
	static evalue_def_t *last_evalue_def() { return &evd_resolution; }
};

#endif
