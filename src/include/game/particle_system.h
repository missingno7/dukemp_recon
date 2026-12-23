// Particles and debris of projectiles, dissolving monsters and effects: a plain object inside its owner. Layout from 0xc5fc0..0xc8ee0
// of duke_base; all names are ours.
#ifndef GAME_PARTICLE_SYSTEM_H
#define GAME_PARTICLE_SYSTEM_H
#include "game/game.h"
#include "game/game_types.h"
#include "game/model_effect.h"
#include "p3/if_ci.h"

enum psys_collision_t {	// what a particle does when it hits something; see psys_particle_t::set_collision
	PSYS_COLLIDE_NONE,
	PSYS_COLLIDE_STOP,
	PSYS_COLLIDE_BOUNCE,
	PSYS_COLLIDE_GROUND,	// disappears on the ground
	PSYS_COLLIDE_SPLASH	// breaks into three smaller ones on the ground
};

struct psys_particle_t : public sprite_t {	// size 0x94
	psys_particle_t *next;	// 0x2c
	vec3_t velocity;	// 0x30
	bool gravity;	// 0x3c
	float life;	// 0x40
	float shrink;	// 0x44
	int additive;	// 0x48
	float alpha;	// 0x4c
	float fade;	// 0x50
	float spin;	// 0x54
	float rest_rotation;	// 0x58, once it has stopped
	float trail_delay;	// 0x5c
	vec3_t trail_position;	// 0x60
	int is_trail;	// 0x6c
	int collision;	// 0x70, psys_collision_t
	int trail;	// 0x74, 1 or 2
	float ground;	// 0x78, height of the ground below
	int ground_state;	// 0x7c, 1: not known yet, 2: none below
	vec3_t ground_normal;	// 0x80
	bool stopped;	// 0x8c
	float depth;	// 0x90, sort key
	void set_collision(int type)	// 0xc8ee0
	{
		switch (type) {
		case PSYS_COLLIDE_NONE:
			collision = PSYS_COLLIDE_NONE;
			break;
		case PSYS_COLLIDE_STOP:
			collision = PSYS_COLLIDE_STOP;
			break;
		case PSYS_COLLIDE_BOUNCE:
			collision = PSYS_COLLIDE_BOUNCE;
			break;
		case PSYS_COLLIDE_GROUND:
			ground_state = 1;
			collision = PSYS_COLLIDE_GROUND;
			break;
		case PSYS_COLLIDE_SPLASH:
			ground_state = 1;
			collision = PSYS_COLLIDE_SPLASH;
			break;
		default:
			collision = PSYS_COLLIDE_NONE;
			break;
		}
	}
};

// Copy of one part of a skeletal model
struct psys_mesh_part_t {	// size 0x1c
	c_item_t *shader;	// 0x0
	int index;	// 0x4
	vec3_t *data;	// 0x8, positions, normals and indices
	int vertex_count;	// 0xc
	int index_count;	// 0x10
	int size;	// 0x14
	psys_mesh_part_t *next;	// 0x18
};

struct psys_mesh_t {	// size 0x20
	bool used;	// 0x0
	float min_size;	// 0x4
	float max_size;	// 0x8
	int min_count;	// 0xc
	int max_count;	// 0x10
	skmod_model_t *item;	// 0x14
	psys_mesh_part_t *parts;	// 0x18
	int decal_type;	// 0x1c, see psys_debris_t
};

// A piece that flies away: one of the meshes of the system
struct psys_debris_t {	// size 0x78
	vec3_t rotation;	// 0x0
	vec3_t spin;	// 0xc
	vec3_t position;	// 0x18
	vec3_t velocity;	// 0x24
	float life;	// 0x30
	float size;	// 0x34
	float shrink;	// 0x38
	bool gravity;	// 0x3c
	bool field_3d;	// 0x3d
	float alpha;	// 0x40
	unsigned long color;	// 0x44
	float fade;	// 0x48
	int fade_state;	// 0x4c, 1: waits for fade_delay, 2: fades
	float fade_delay;	// 0x50
	c_item_t *model;	// 0x54
	int collision;	// 0x58, 1: stop, 2: bounce, 3: rest, 4: splash
	int decal_count;	// 0x5c
	int decal_type;	// 0x60, 1..3: decal_1, decal_2 or decal_3 of the system
	bool stopped;	// 0x64
	psys_debris_t *next;	// 0x68
	float trail_time;	// 0x6c
	int trail;	// 0x70, 1: smoke, 2: electricity
	psys_mesh_t *mesh;	// 0x74
};

// Up to three sounds, played in turn
struct psys_sounds_t {	// size 0x14
	snd_element_t *sounds[3];	// 0x0
	int index;	// 0xc
	int count;	// 0x10
	psys_sounds_t()
	{
		memset(sounds, 0, sizeof(sounds));
		index = 0;
		count = 3;
	}
	snd_element_t *next()	// 0xc8ec0
	{
		snd_element_t *sound = sounds[index];
		index++;
		if (index >= count)
			index = 0;
		return sound;
	}
	~psys_sounds_t() {}
	// loads the sound into the first `count' slots, which the user sets; inlined into the users
	void load(const char *name, entity_proc_t *server)
	{
		if (snd_new) {
			for (int i = 0; i < count; i++) {
				if (sounds[i])
					snd_delete(sounds[i]);
				sounds[i] = snd_new(name, 0, server);
			}
		}
	}
	void release()
	{
		for (int i = 0; i < 3; i++) {
			if (sounds[i])
				snd_delete(sounds[i]);
			sounds[i] = 0;
		}
	}
};

class particle_system_t {	// size 0x2c8
public:
	vec3_t gravity;	// 0x4
	float radius_squared;	// 0x10
	vec3_t origin;	// 0x14
	psys_debris_t *first_debris;	// 0x20
	psys_particle_t *first;	// 0x24
	psys_mesh_t meshes[6];	// 0x28
	unsigned long color;	// 0xe8
	tmatcher_t stop_matcher;	// 0xec
	tmatcher_t coll_matcher;	// 0x110
	psys_sounds_t sounds;	// 0x134
	float sprite_width;	// 0x148
	float sprite_height;	// 0x14c
	int debris_type;	// 0x150
	dstring_t decal_1;	// 0x154
	dstring_t decal_2;	// 0x158
	dstring_t decal_3;	// 0x15c
	model_electric_t electric;	// 0x160
	bool oriented;	// 0x270, the sprites point in the direction they fly
	psys_debris_t *debris;	// 0x274
	int max_debris;	// 0x278
	int used_debris;	// 0x27c
	psys_debris_t *unused_debris;	// 0x280
	int debris_count;	// 0x284
	vec3_t debris_center;	// 0x288
	psys_particle_t *particles;	// 0x294
	int max_particles;	// 0x298
	int used;	// 0x29c
	psys_particle_t *unused;	// 0x2a0
	psys_particle_t **sorted;	// 0x2a4
	bool sort;	// 0x2a8
	int count;	// 0x2ac
	c_item_t *shader;	// 0x2b0
	vec3_t center;	// 0x2b4
	entity_proc_t *server;	// 0x2c0
	float frame_time;	// 0x2c4
	particle_system_t();	// 0xc5fc0
	virtual ~particle_system_t();	// 0xc6160
	void release();	// 0xc6250
	void set_shader(const char *name);	// 0xc6300
	void alloc(int particle_count, int debris_count);	// 0xc6330
	void update(entity_proc_t *server);	// 0xc6470
	void draw(const vec3_t &camera, bool identity);	// 0xc64a0
	void draw_particles();	// 0xc64e0
	psys_particle_t *add_particle();	// 0xc6690
	void remove_particle(psys_particle_t *p);	// 0xc6710
	void add_trail(psys_particle_t *p);	// 0xc6750
	void add_ghosts(psys_particle_t *p);	// 0xc6970
	void move_particles();	// 0xc6a60
	void apply_gravity(vec3_t *velocity);	// 0xc6d40
	void collide_stop(psys_particle_t *p);	// 0xc6d90
	void collide_bounce(psys_particle_t *p);	// 0xc6e70
	void collide_ground(psys_particle_t *p);	// 0xc7110
	void collide_splash(psys_particle_t *p);	// 0xc71f0
	void get_hit_normal(vec3_t *normal);	// 0xc7560
	void add_to_bounds(const vec3_t &position);	// 0xc75f0
	bool active();	// 0xc7630
	void copy_meshes();	// 0xc7650
	void copy_mesh(psys_mesh_t *mesh);	// 0xc76a0
	psys_debris_t *add_debris();	// 0xc77f0
	void remove_debris(psys_debris_t *d);	// 0xc78a0
	void move_debris();	// 0xc78d0
	double get_tdelta() const { return server->loc_tdelta; }	// inline getter, existence and name inferred (as entity_t): 0xc7db0
	void move_debris_1();	// 0xc7db0, for debris_type 1
	void draw_debris();	// 0xc8090
	void draw_debris_mesh(psys_debris_t *d, vec3_t *camera);	// 0xc81c0
	void debris_stop(psys_debris_t *d);	// 0xc82f0
	void debris_bounce(psys_debris_t *d);	// 0xc8400
	void debris_rest(psys_debris_t *d);	// 0xc86e0
	void debris_splash(psys_debris_t *d);	// 0xc87e0
};

#endif
