// arrow: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ARROW_E_H
#define GAME_ARROW_E_H
#include "game/game_types.h"

extern const char *classname_arrow;

class arrow_e : public object_e {	// size 0xa60
public:
	sprite_t sprite;	// 0xa14
	c_item_t *shader;	// 0xa40
	c_item_t *ground_shader;	// 0xa44
	vec3_t *ground_vertices;	// 0xa48, six positions, then six texture coordinates
	vec3_t ground_pos;	// 0xa4c
	float ground_yaw;	// 0xa58
	bool on_ground;	// 0xa5c, a second arrow lies on the ground
	arrow_e();
	virtual ~arrow_e();
	virtual const char *get_classname() { return classname_arrow; }
	virtual const char *get_default_name() { return classname_arrow; }
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
};

arrow_e *create_arrow(entity_proc_t *server, vec3_t pos, float rotation, bool on_ground, vec3_t ground_pos, float ground_yaw);	// 0xce0a0

#endif
