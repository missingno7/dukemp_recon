// explo_effect1: explosion made of a flash and four layers of sprites, described by "explo1_desc" of a definition file. Layout and slots recovered
// by tools/classgen.py; the names are ours, those of the parameters follow the keys that init reads.
#ifndef GAME_EXPLO_EFFECT1_E_H
#define GAME_EXPLO_EFFECT1_E_H
#include "game/game_types.h"

extern const char *classname_explo_effect1;

enum effect_collision_t {	// what a particle does when it hits something
	EFFECT_COLLIDE_NONE,
	EFFECT_COLLIDE_STOP,
	EFFECT_COLLIDE_BOUNCE,
	EFFECT_COLLIDE_GROUND	// disappears on the ground
};

enum effect_event_type_t {
	EFFECT_EVENT_END,
	EFFECT_EVENT_FLASH,
	EFFECT_EVENT_SPHERE,
	EFFECT_EVENT_TENDRILS,
	EFFECT_EVENT_RING,
	EFFECT_EVENT_SPARK,
	EFFECT_EVENT_SPARKS_END
};

enum effect_layer_type_t {
	EFFECT_LAYER_SPHERE,
	EFFECT_LAYER_TENDRIL,
	EFFECT_LAYER_RING,
	EFFECT_LAYER_SPARK,
	EFFECT_LAYER_COUNT
};

struct effect_particle_t : public sprite_t {	// size 0x84
	int layer;	// 0x2c
	vec3_t velocity;	// 0x30
	float life;	// 0x3c
	float shrink;	// 0x40
	bool gravity;	// 0x44
	int additive;	// 0x48
	float alpha;	// 0x4c
	float fade;	// 0x50
	int collision;	// 0x54, effect_collision_t
	int trail_state;	// 0x58, 1: leaves smoke if trail is 1, a ghost if trail is 2
	float ground;	// 0x5c, height of the ground below
	int ground_state;	// 0x60, 1: not known yet, 2: none below
	float trail_time;	// 0x64
	vec3_t trail_position;	// 0x68
	int trail;	// 0x74, 1: smoke, 2: ghosts
	float spin;	// 0x78
	float depth;	// 0x7c
	effect_particle_t *next;	// 0x80
	effect_particle_t()	// 0xd1cd0
	{
		rotation = 0.0f;
		uv0.set(0.0f, 0.0f);
		uv1.set(1.0f, 1.0f);
		next_sprite = 0;
		next = 0;
		trail = 0;
	}
	~effect_particle_t() {}
};

struct effect_layer_t {	// size 0x654
	c_item_t *shader;	// 0x0
	vec3_t position;	// 0x4
	sprite_t *sprites[400];	// 0x10
	int count;	// 0x650
};

struct effect_event_t {	// size 0xc
	bool used;	// 0x0
	int type;	// 0x4
	float time;	// 0x8
};

class explo_effect1_e : public object_e {	// size 0x2550
public:
	float scale;	// 0xa14
	bool finished;	// 0xa18
	float gravity_scale;	// 0xa1c
	float max_fall_speed;	// 0xa20
	vec3_t gravity;	// 0xa24
	float frame_time;	// 0xa30
	effect_event_t events[10];	// 0xa34
	vec3_t vertices[6];	// 0xaac
	vec2_t texcoords[6];	// 0xaf4
	unsigned long colors[6];	// 0xb24
	c_item_t *flash_shader;	// 0xb3c
	vec3_t flash_position;	// 0xb40
	float flash_size;	// 0xb4c
	float flash_time;	// 0xb50
	float flash_alpha;	// 0xb54
	float flash_fade;	// 0xb58
	float flash_fade_time;	// 0xb5c
	int flash_additive;	// 0xb60
	char unk_b64[12];
	float flash_shader_time;	// 0xb70
	bool flash_active;	// 0xb74
	effect_layer_t layers[EFFECT_LAYER_COUNT];	// 0xb78
	bool sparks_allowed;	// 0x24c8
	vec3_t surface_rotation;	// 0x24cc
	bool on_surface;	// 0x24d8
	float flash_active_time;	// 0x24dc
	float flash_scale;	// 0x24e0
	float sphere_particle_time_min;	// 0x24e4
	float sphere_particle_time_max;	// 0x24e8
	float sphere_particle_scale;	// 0x24ec
	int sphere_particles;	// 0x24f0
	float sphere_radius_start;	// 0x24f4
	float sphere_expand_speed_min;	// 0x24f8
	float sphere_expand_speed_max;	// 0x24fc
	float sphere_rotate_speed;	// 0x2500
	float tendril_active_time;	// 0x2504
	float tendril_particle_scale;	// 0x2508
	float tendril_stem_form_time;	// 0x250c
	int tendril_stems;	// 0x2510
	float ring_active_time;	// 0x2514
	float ring_particle_scale;	// 0x2518
	int ring_particles;	// 0x251c
	float ring_expand_speed;	// 0x2520
	float ring_radius_start_min;	// 0x2524
	float ring_radius_start_max;	// 0x2528
	float ring_rotate_speed;	// 0x252c
	float spark_repeat_rand_time;	// 0x2530
	effect_particle_t *particles;	// 0x2534
	int max_particles;	// 0x2538
	int used;	// 0x253c
	effect_particle_t *first;	// 0x2540
	effect_particle_t *unused;	// 0x2544
	char unk_2548[4];
	int count;	// 0x254c
	explo_effect1_e();
	virtual ~explo_effect1_e();
	virtual const char *get_classname() { return classname_explo_effect1; }
	virtual const char *get_default_name() { return "Selectable_Debris"; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	void init_flash();	// 0xcfab0
	void add_sphere();	// 0xcfb80
	void add_tendrils();	// 0xcfda0
	void add_ring();	// 0xcff60
	void add_spark();	// 0xd0120
	void place_on_sphere(vec3_t *position, vec3_t *direction, float radius);	// 0xd0270
	void place_on_hemisphere(vec3_t *position, vec3_t *direction, float radius);	// 0xd0360
	void place_on_ring(vec3_t *position, vec3_t *direction, float min_radius, float max_radius);	// 0xd0470
	void draw_flash();	// 0xd0620
	void move_particles();	// 0xd08b0
	void add_ghosts(effect_particle_t *p);	// 0xd0a70
	void add_trail(effect_particle_t *p);	// 0xd0bc0
	void draw_particles();	// 0xd0e80
	void apply_gravity(vec3_t *velocity);	// 0xd1030
	void collide_stop(effect_particle_t *p);	// 0xd10a0
	void collide_bounce(effect_particle_t *p);	// 0xd1170
	void collide_ground(effect_particle_t *p);	// 0xd1370
	effect_particle_t *add_particle(int layer);	// 0xd1430
	void remove_particle(effect_particle_t *p);	// 0xd14b0
	void add_event(float time, int type);	// 0xd14f0
	int find_free_event();	// 0xd1530
	void run_events();	// 0xd1550
	void start_event(int type);	// 0xd15b0
	void find_surface();	// 0xd1680
};

#endif
