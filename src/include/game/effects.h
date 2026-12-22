// Effects on the surface of a sphere, a mesh or a model: electricity, fire and glowing slime (0xca650..0xcc2b0 of duke_base).
// All names are ours. A description says where the effect runs; the effect keeps a copy of it.
#ifndef GAME_EFFECTS_H
#define GAME_EFFECTS_H
#include "game/electric_finger.h"
#include "game/particle_system.h"

enum effect_shape_t {
	EFFECT_SPHERE,
	EFFECT_MESH,
	EFFECT_MODEL
};

struct electric_desc_t {	// size 0x1c
	int shape;	// 0x0, effect_shape_t
	dstring_t spark_shader;	// 0x4
	dstring_t flash_shader;	// 0x8
	dstring_t finger_shader;	// 0xc
	int spark_count;	// 0x10
	bool sparks;	// 0x14
	int segments;	// 0x18
	electric_desc_t()	// 0x3cec0
	{
		spark_shader.set("shaders/particles/electric_finger_spark.shd");
		flash_shader.set("shaders/particles/electric_finger_flash.shd");
		finger_shader.set("shaders/particles/electric_finger.shd");
		sparks = true;
		segments = 20;
		spark_count = 3;
	}
};

struct electric_sphere_desc_t : public electric_desc_t {	// size 0x20
	float radius;	// 0x1c
	electric_sphere_desc_t() { shape = EFFECT_SPHERE; }
};

struct electric_mesh_desc_t : public electric_desc_t {	// size 0x40
	vec3_t *vertices;	// 0x1c
	vec3_t *normals;	// 0x20
	unsigned int vertex_count;	// 0x24
	unsigned short *indices;	// 0x28
	unsigned int index_count;	// 0x2c
	float offset;	// 0x30, distance from the surface
	float min_delay;	// 0x34
	float max_delay;	// 0x38
	int finger_count;	// 0x3c, negative: by the number of vertices
	electric_mesh_desc_t()
	{
		shape = EFFECT_MESH;
		offset = 10.0f;
		min_delay = 0.02f;
		max_delay = 0.02f;
		finger_count = -1;
	}
};

struct electric_model_desc_t : public electric_desc_t {	// size 0x20
	c_item_t *model;	// 0x1c
	electric_model_desc_t() { shape = EFFECT_MODEL; }
};

class electric_effect_t {	// size 0x3f8
public:
	electric_desc_t *desc;	// 0x4
	c_item_t *flash_shader;	// 0x8
	vec3_t flash_vertices[6];	// 0xc
	vec2_t flash_texcoords[6];	// 0x54
	unsigned long flash_colors[6];	// 0x84
	bool flash;	// 0x9c
	vec3_t flash_position;	// 0xa0
	float flash_alpha;	// 0xac
	float flash_fade;	// 0xb0
	float flash_time;	// 0xb4
	particle_system_t particles;	// 0xb8
	electric_finger_t *fingers[8];	// 0x380
	int finger_count;	// 0x3a0
	float last_time[8];	// 0x3a4
	float delay[8];	// 0x3c4
	float min_delay;	// 0x3e4
	float delay_range;	// 0x3e8
	float next_flash;	// 0x3ec
	float flash_interval;	// 0x3f0
	bool sparks;	// 0x3f4
	electric_effect_t();	// 0xca650
	virtual ~electric_effect_t();	// 0xca6e0
	void init(const electric_mesh_desc_t &desc);	// 0xca7c0
	void init(const electric_model_desc_t &desc);	// 0xca940
	void create_fingers();	// 0xcaa70
	float random_delay();	// 0xcac30
	void init_flash();	// 0xcac90
	void init_particles();	// 0xcad50
	void update(entity_proc_t *server);	// 0xcadf0
	void draw(const vec3_t &camera);	// 0xcb140
	void draw_flash();	// 0xcb220
	void fade_flash(entity_proc_t *server);	// 0xcb3c0
	void add_sparks(int count, vec3_t position);	// 0xcb440
	bool is_active();	// 0xcb630
	void set_active(bool active);	// 0xcb650
	void set_interval(float interval) { flash_interval = interval; }
	void random_on_sphere(vec3_t *position, float radius);	// 0xcc040, the linker folded the copies of the three effects
};

struct fire_desc_t {
	int shape;	// 0x0
	dstring_t shader;	// 0x4
	fire_desc_t() { shader.set("shaders/effects/fire.shd"); }
};

struct fire_sphere_desc_t : public fire_desc_t {	// size 0xc
	float radius;	// 0x8
	fire_sphere_desc_t() { shape = EFFECT_SPHERE; }
};

struct fire_mesh_desc_t : public fire_desc_t {	// size 0x20
	vec3_t *vertices;	// 0x8
	vec3_t *normals;	// 0xc
	int vertex_count;	// 0x10
	unsigned short *indices;	// 0x14
	unsigned int index_count;	// 0x18
	float offset;	// 0x1c, distance from the surface
	fire_mesh_desc_t()
	{
		shape = EFFECT_MESH;
		offset = 10.0f;
	}
};

class fire_effect_t {	// size 0x5e4
public:
	fire_desc_t *desc;	// 0x4
	particle_system_t systems[2];	// 0x8, fire and smoke
	float rate;	// 0x598, particles per second
	float time;	// 0x59c
	bool drawn;	// 0x5a0, the matrix is valid
	matrix_t matrix;	// 0x5a4
	fire_effect_t();	// 0xcb690
	virtual ~fire_effect_t();	// 0xcb700
	void set_rate(float rate);	// 0xcb790
	void init(const fire_mesh_desc_t &desc);	// 0xcb7f0
	void init_particles();	// 0xcb8c0
	void update(entity_proc_t *server);	// 0xcb9d0
	void draw(const vec3_t &camera, float frame_time);	// 0xcba60
	void add(int count);	// 0xcbab0
	void add_smoke(int count, psys_particle_t *source);	// 0xcbc20
	bool active();	// 0xcbcc0
	void random_on_sphere(vec3_t *position, float radius);	// 0xcc040
};

struct glow_desc_t {
	int shape;	// 0x0
	dstring_t shader;	// 0x4
	glow_desc_t() { shader.set("shaders/effects/glopp_glow.shd"); }
};

struct glow_sphere_desc_t : public glow_desc_t {	// size 0xc
	float radius;	// 0x8
	glow_sphere_desc_t() { shape = EFFECT_SPHERE; }
};

struct glow_mesh_desc_t : public glow_desc_t {	// size 0x28
	vec3_t *vertices;	// 0x8
	vec3_t *normals;	// 0xc
	int vertex_count;	// 0x10
	unsigned short *indices;	// 0x14
	unsigned int index_count;	// 0x18
	float offset;	// 0x1c, distance from the surface
	char unk_20[8];
	glow_mesh_desc_t()
	{
		shape = EFFECT_MESH;
		offset = 10.0f;
	}
};

class glow_effect_t {	// size 0x31c
public:
	glow_desc_t *desc;	// 0x4
	matrix_t matrix;	// 0x8
	particle_system_t particles;	// 0x48
	float rate;	// 0x310, particles per second
	float time;	// 0x314
	bool drawn;	// 0x318, the matrix is valid
	glow_effect_t();	// 0xcbcf0
	virtual ~glow_effect_t();	// 0xcbd40
	void set_rate(float rate);	// 0xcbdc0
	void init(const glow_mesh_desc_t &desc);	// 0xcbe20
	void init_particles();	// 0xcbef0
	void update(entity_proc_t *server);	// 0xcbf80
	void draw(const vec3_t &camera, float frame_time);	// 0xcc000
	void add(int count);	// 0xcc140
	bool active();	// 0xcc2b0
	void random_on_sphere(vec3_t *position, float radius);	// 0xcc040
};

#endif
