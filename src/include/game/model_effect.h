// Effects that cover the skin of a skeletal model: electricity, fire and glowing slime (0xccaa0..0xcda00 of duke_base). All names are ours.
#ifndef GAME_MODEL_EFFECT_H
#define GAME_MODEL_EFFECT_H
#include "game/game.h"

class electric_effect_t;
class fire_effect_t;
class glow_effect_t;

// Data of a skeletal model, as far as it is used here
#include "plugins/granny.h"
struct effect_skin_t {
	int unk_0;	// members: skmod_inst_t in src/skmod/skmod.cpp
	void *unk_4;
	granny_sequence_t unk_8;
	granny_state_t unk_10;
	granny_rendering_t unk_dc;
	bool unk_e4;
	int unk_e8;
	vec3_t unk_ec;
	float unk_f8;
	void *unk_fc;
	int part_count;	// 0x100
	int unk_104[4];
	int *vertex_counts;	// 0x114
	unsigned int *index_counts;	// 0x118
};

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
	model_effect_t();	// 0xcca60
	virtual ~model_effect_t();	// 0xcca90
	virtual void set_model(skmod_model_t *model) {}
	virtual void update(entity_proc_t *server) {}
	virtual void draw(const vec3_t &camera, float frame_time) {}
	virtual void stop() {}
	virtual bool active() { return false; }
};

class model_electric_t : public model_effect_t {	// size 0x110
public:
	model_effect_part_t<electric_effect_t> parts[12];	// 0x4
	int part_count;	// 0xf4
	float copy_delay;	// 0xf8
	skmod_model_t *model;	// 0xfc
	dstring_t spark_shader;	// 0x100
	dstring_t flash_shader;	// 0x104
	dstring_t finger_shader;	// 0x108
	bool sparks;	// 0x10c
	model_electric_t();	// 0xccaa0
	virtual ~model_electric_t();	// 0xccb80
	virtual void set_model(skmod_model_t *model);	// 0xccc40
	virtual void update(entity_proc_t *server);	// 0xcd040
	virtual void draw(const vec3_t &camera, float frame_time);	// 0xcd0b0
	virtual void stop();	// 0xccfc0
	virtual bool active();	// 0xcd000
	void copy_parts();	// 0xccf70, the linker folded the copies of the three classes
};

class model_fire_t : public model_effect_t {	// size 0x100
public:
	model_effect_part_t<fire_effect_t> parts[12];	// 0x4
	int part_count;	// 0xf4
	float copy_delay;	// 0xf8
	skmod_model_t *model;	// 0xfc
	model_fire_t();	// 0xcd0f0
	virtual ~model_fire_t();	// 0xcd140
	virtual void set_model(skmod_model_t *model);	// 0xcd1d0
	virtual void update(entity_proc_t *server);	// 0xcd4c0
	virtual void draw(const vec3_t &camera, float frame_time);	// 0xcd530
	virtual void stop();	// 0xcd450
	virtual bool active();	// 0xcd480
	void copy_parts();	// 0xccf70, the linker folded the copies of the three classes
};

class model_glow_t : public model_effect_t {	// size 0x100
public:
	model_effect_part_t<glow_effect_t> parts[12];	// 0x4
	int part_count;	// 0xf4
	float copy_delay;	// 0xf8
	skmod_model_t *model;	// 0xfc
	model_glow_t();	// 0xcd580
	virtual ~model_glow_t();	// 0xcd5d0
	virtual void set_model(skmod_model_t *model);	// 0xcd660
	virtual void update(entity_proc_t *server);	// 0xcd950
	virtual void draw(const vec3_t &camera, float frame_time);	// 0xcd9c0
	virtual void stop();	// 0xcd8e0
	virtual bool active();	// 0xcd910
	void copy_parts();	// 0xccf70, the linker folded the copies of the three classes
};

#endif
