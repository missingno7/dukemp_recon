// actor_proj_laser_bolt: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_LASER_BOLT_E_H
#define GAME_ACTOR_PROJ_LASER_BOLT_E_H
#include "game/gen/class_12da78.h"

extern const char *classname_actor_proj_laser_bolt;

// Two triangles of a beam or of a mark. Name ours.
struct laser_quad_t {	// size 0x94
	vec3_t pos[6];	// 0x0
	float uv[6][2];	// 0x48, pairs like vec2_t: the constructor has no element constructor
	unsigned long color[6];	// 0x78
	c_item_t *shader;	// 0x90
	void set_uv(int i, float u, float v) { uv[i][0] = u; uv[i][1] = v; }	// name ours
};

class actor_proj_laser_bolt_e : public class_12da78 {	// size 0xddc
public:
	laser_quad_t beam;	// 0xbd4
	float max_length;	// 0xc68
	float length;	// 0xc6c
	float end_length;	// 0xc70
	int stage;	// 0xc74
	vec3_t saved_velocity;	// 0xc78
	vec3_t start_pos;	// 0xc84
	vec3_t decal_from;	// 0xc90
	vec3_t decal_to;	// 0xc9c
	bool decal_pending;	// 0xca8
	snd_element_t *hit_sound;	// 0xcac
	vec3_t heat_shape[6];	// 0xcb0
	laser_quad_t heat;	// 0xcf8
	vec3_t field_d8c;	// 0xd8c
	float heat_size;	// 0xd98
	char unk_d9c[8];
	float heat_fade;	// 0xda4
	char unk_da8[8];
	bool field_db0;	// 0xdb0
	vec3_t hit_velocity;	// 0xdb4
	vec3_t hit_point;	// 0xdc0
	int hit_state;	// 0xdcc
	vec3_t hit_rotation;	// 0xdd0
	actor_proj_laser_bolt_e();
	virtual ~actor_proj_laser_bolt_e();
	virtual const char *get_classname() { return classname_actor_proj_laser_bolt; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_131(const char *key, float value);
	virtual void vf_136();	// slot 136
	void sub_48850(const vec3_t &from, vec3_t &to);
	void sub_48a40();
	void sub_48b70();
};

#endif
