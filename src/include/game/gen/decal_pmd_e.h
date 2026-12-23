// decal_pmd: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_DECAL_PMD_E_H
#define GAME_DECAL_PMD_E_H
#include "game/game.h"

// One model on a surface. Names ours.
struct pmd_shard_t {	// size 0x2c
	vec3_t position;	// 0x0, relative to the parent
	vec3_t direction;	// 0xc
	vec3_t rotation;	// 0x18
	object_e *parent;	// 0x24
	bool permanent;	// 0x28
};

class decal_pmd_e : public decal_e {	// size 0x12e8
public:
	char model_name[64];	// 0xa5c
	char model_skins[16][64];	// 0xa9c
	vec3_t model_rotation;	// 0xe9c
	vec3_t model_scale;	// 0xea8
	char play_animation[1024];	// 0xeb4
	char rand_rotation[3];	// 0x12b4
	bool clip2plane;	// 0x12b7
	int model_skins_count;	// 0x12b8
	vdatalist_t shards;	// 0x12bc
	bmem_manager shard_mm;	// 0x12cc
	unsigned char rand_axes;	// 0x12e0: 1 x, 2 y, 4 z
	c_item_t *model;	// 0x12e4
	decal_pmd_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_clip2plane; }
	virtual const char *get_classname() { return "decal_pmd"; }
	virtual const char *get_default_name() { return "decal_pmd"; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void new_at(const colldesc_t *, void *, bool);
	virtual bool remove(int);
	virtual int remove_from(tmatcher_t *);
	virtual void die();
	c_item_t *load_model();
	static evalue_def_t evd_dimensions, evd_model_name, evd_model_skins, evd_model_rotation, evd_model_scale, evd_play_animation, evd_rand_rotation, evd_clip2plane;
	static evalue_def_t *last_evalue_def() { return &evd_clip2plane; }
};

#endif
