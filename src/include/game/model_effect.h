// Effects that cover the skin of a skeletal model: electricity, fire and glowing slime (0xccaa0..0xcda00 of duke_base). All names are ours.
#ifndef GAME_MODEL_EFFECT_H
#define GAME_MODEL_EFFECT_H
#include "game/game.h"

class electric_effect_t;
class fire_effect_t;
class glow_effect_t;

// Skinned copy of one part of the model with the effect that runs on it.
template <class T> struct model_effect_part_t {	// size 0x14
	int index;	// 0x0
	int vertex_count;	// 0x4
	int size;	// 0x8
	vec3_t *data;	// 0xc, positions, normals and indices
	T *effect;	// 0x10
};

class model_effect_t {	// size 0x4
public:
	model_effect_t() {}
	virtual ~model_effect_t() {}
	virtual void set_model(c_item_t *model) {}
	virtual void update(entity_proc_t *server) {}
	virtual void draw(const vec3_t &camera, bool identity) {}
	virtual void stop() {}
	virtual bool active() { return false; }
};

class model_electric_t : public model_effect_t {	// size 0x110
public:
	model_effect_part_t<electric_effect_t> parts[12];	// 0x4
	int part_count;	// 0xf4
	float copy_delay;	// 0xf8
	c_item_t *model;	// 0xfc
	dstring_t spark_shader;	// 0x100
	dstring_t flash_shader;	// 0x104
	dstring_t finger_shader;	// 0x108
	bool sparks;	// 0x10c
	model_electric_t();
	virtual ~model_electric_t();
	virtual void set_model(c_item_t *model);
	virtual void update(entity_proc_t *server);
	virtual void draw(const vec3_t &camera, bool identity);
	virtual void stop();
	virtual bool active();
	void copy_parts();	// 0xccf70
};

#endif
