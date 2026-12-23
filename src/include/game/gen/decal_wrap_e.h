// decal_wrap: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_DECAL_WRAP_E_H
#define GAME_DECAL_WRAP_E_H
#include "game/game.h"

// One decal: triangles cut out of the surface. The arrays follow the record. Names ours.
struct decal_shard_t {	// size 0x24
	vec3_t *points;	// 0x0
	vec2_t *coords;	// 0x4
	unsigned long *colors;	// 0x8
	unsigned short *indexes;	// 0xc
	unsigned int point_count;	// 0x10
	unsigned int index_count;	// 0x14
	object_e *parent;	// 0x18, the decal moves with it
	float radius;	// 0x1c
	bool permanent;	// 0x20
	vec3_t &new_point(int i) { return points[point_count + i]; }	// name ours: its call sites decide what the compiler expands in new_at
};

// What new_at gets for a decal_wrap and a decal; decal_scaled gets a decal_params_t. Names ours.
struct decal_wrap_params_t {	// size 0x30
	float rotation;	// 0x0
	float scale_x;	// 0x4
	float scale_y;	// 0x8
	float width;	// 0xc
	float height;	// 0x10
	float max_angle;	// 0x14
	vec3_t up;	// 0x18
	float field_24;	// 0x24
	int no_decal_count;	// 0x28
	int *no_decal_materials;	// 0x2c
};

class decal_wrap_e : public decal_e {	// size 0xaf0
public:
	char shader[64];	// 0xa5c
	vec4_t color;	// 0xa9c
	float x_scale;	// 0xaac
	float y_scale;	// 0xab0
	float alpha;	// 0xab4
	float angle;	// 0xab8
	unsigned long max_points;	// 0xabc
	int shard_size;	// 0xac0, with the arrays
	unsigned long wrap_type;	// 0xac4
	vdatalist_t shards;	// 0xac8
	bmem_manager shard_mm;	// 0xad8
	c_item_t *shader_item;	// 0xaec
	decal_wrap_e();
	virtual evalue_def_t *get_evalue_root();
	virtual const char *get_classname() { return "decal_wrap"; }
	virtual const char *get_default_name() { return "decal_wrap"; }
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void new_at(const colldesc_t *, void *, bool);
	virtual bool remove(int);
	virtual int remove_from(tmatcher_t *);
	virtual void die();
	virtual void compute_shard_size();	// slot 99
	virtual decal_shard_t *new_shard();	// slot 100
	void clip_triangle(axial_t *axial, float width, float height, float depth, decal_shard_t *shard);	// 0x10b410, name ours
	static evalue_def_t evd_shader, evd_x_scale, evd_y_scale, evd_color, evd_alpha, evd_angle, evd_max_points, evd_wrap_type;
	static evalue_def_t *last_evalue_def() { return &evd_wrap_type; }
};

#endif
