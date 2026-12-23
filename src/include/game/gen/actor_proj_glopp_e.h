// actor_proj_glopp: layout and slots recovered by tools/classgen.py; the names are ours.
#ifndef GAME_ACTOR_PROJ_GLOPP_E_H
#define GAME_ACTOR_PROJ_GLOPP_E_H
#include "game/gen/class_12da78.h"
#include "game/puddle.h"
#include "game/particle_system.h"

extern const char *classname_actor_proj_glopp;

class flashlight_e;

// Up to N sounds, played in turn; as psys_sounds_t. A template because its empty destructor still has a state of its own in 0x3ddd0. Names ours.
template<int N> struct sound_cycle_t {
	snd_element_t *sounds[N];
	int index;
	int count;
	sound_cycle_t()
	{
		memset(sounds, 0, sizeof(sounds));
		index = 0;
		count = N;
	}
	~sound_cycle_t() {}
	snd_element_t *next()
	{
		snd_element_t *sound = sounds[index];
		index++;
		if (index >= count)
			index = 0;
		return sound;
	}
	void play(vec3_t position)
	{
		snd_element_t *sound = next();
		if (sound) {
			snd_position(sound, position);
			snd_play(sound);
		}
	}
	bool playing()
	{
		for (int i = 0; i < count; i++) {
			if (sounds[i] && snd_playing(sounds[i]))
				return true;
		}
		return false;
	}
	void load(const char *name, entity_proc_t *server)
	{
		if (snd_new) {
			for (int i = 0; i < count; i++) {
				if (sounds[i])
					snd_delete(sounds[i]);
				sounds[i] = snd_new(name, 1, server);
			}
		}
	}
	void release()
	{
		for (int i = 0; i < N; i++) {
			if (sounds[i])
				snd_delete(sounds[i]);
			sounds[i] = 0;
		}
	}
};

// Two triangles that are scaled before they are drawn. Name ours.
struct glopp_quad_t {	// size 0xdc
	vec3_t shape[6];	// 0x0
	vec3_t pos[6];	// 0x48, the shape in its present size
	vec2_t uv[6];	// 0x90
	unsigned long color[6];	// 0xc0
	c_item_t *shader;	// 0xd8
	void set_scale(float scale)
	{
		for (int i = 0; i < 6; i++) {
			pos[i][0] = shape[i][0] * scale;
			pos[i][1] = shape[i][1] * scale;
		}
	}
};

enum glopp_state_t {
	GLOPP_IDLE,
	GLOPP_ACTIVE,	// hurts what it touches
	GLOPP_WAIT	// has hurt somebody, damage_delay runs
};

// One blob of glopp: stretched while it flies, flat as soon as it lies on something. Name ours.
struct glopp_glob_t {	// size 0x5ac
	vec3_t scale;	// 0x0
	vec3_t rotation;	// 0xc
	vec3_t spin;	// 0x18
	vec3_t position;	// 0x24
	vec3_t velocity;	// 0x30
	vec3_t size;	// 0x3c
	vec3_t field_48;	// 0x48
	vec3_t target_scale;	// 0x54, scale moves towards it
	bool gravity;	// 0x60
	bool on_ground;	// 0x61
	bool landed;	// 0x62
	bool flat;	// 0x63
	vec3_t direction;	// 0x64, of the ground below
	vec3_t point;	// 0x70, on the ground below
	bool ground;	// 0x7c, there is ground below
	float spread_time;	// 0x80
	bool touching;	// 0x84
	int side;	// 0x88, the side that is tried next, see spread_glob
	float gravity_factor;	// 0x8c
	float life;	// 0x90
	float alpha;	// 0x94
	unsigned long color;	// 0x98
	unsigned long colors[200];	// 0x9c, for the vertices of the mesh
	float fade;	// 0x3bc
	int fade_state;	// 0x3c0, 1: waits for fade_delay, 2: fades
	float fade_delay;	// 0x3c4
	int collision;	// 0x3c8, 1: stopped by what it hits
	char unk_3cc[8];
	skmod_model_t *model;	// 0x3d4
	glopp_glob_t *next;	// 0x3d8
	psys_mesh_t *mesh;	// 0x3dc
	glopp_quad_t shadow;	// 0x3e0, glow on the ground
	float shadow_scale;	// 0x4bc
	glopp_quad_t halo;	// 0x4c0
	char unk_59c[4];
	float damage_delay;	// 0x5a0
	int state;	// 0x5a4, glopp_state_t
	float touch_time;	// 0x5a8
	glopp_glob_t();	// 0x40cf0
	~glopp_glob_t() {}
};

class actor_proj_glopp_e : public class_12da78 {	// size 0x1040
public:
	puddle_setup_t puddle;	// 0xbd4
	matrix_t puddle_matrix;	// 0xbe4
	vec3_t puddle_rotation;	// 0xc24
	int amount;	// 0xc30
	float spread;	// 0xc34, in degrees
	float min_speed;	// 0xc38
	float max_speed;	// 0xc3c
	bool held;	// 0xc40, the owner moves it
	flashlight_e *light;	// 0xc44
	vec3_t light_pos;	// 0xc48
	int type;	// 0xc54, 0: puddle, 1: permanent puddle, 2: bursts at the first hit
	bool silent;	// 0xc58
	int replicate;	// 0xc5c
	glopp_glob_t *globs;	// 0xc60
	int max_globs;	// 0xc64
	int used;	// 0xc68
	glopp_glob_t *unused;	// 0xc6c
	glopp_glob_t *first;	// 0xc70
	int glob_count;	// 0xc74
	psys_mesh_t meshes[6];	// 0xc78
	vec3_t gravity;	// 0xd38
	float life;	// 0xd44
	c_item_t *halo_shader;	// 0xd48
	c_item_t *shadow_shader;	// 0xd4c
	sound_cycle_t<5> sounds;	// 0xd50
	float field_d6c;	// 0xd6c
	float field_d70;	// 0xd70
	particle_system_t particles;	// 0xd74
	bool spawn_pending;	// 0x103c
	bool done;	// 0x103d
	actor_proj_glopp_e();
	virtual ~actor_proj_glopp_e();
	virtual const char *get_classname() { return classname_actor_proj_glopp; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual void apply_acceleration(const vec3_t &acceleration);
	void alloc_globs(int count);	// 0x3dfc0
	void spawn_globs();	// 0x3e440
	void sub_3e940(vec3_t position);	// moves it
	void move_light();	// 0x3e990
	void finish();	// 0x3e9f0
	void splash(const glopp_glob_t *glob, int min_count, int max_count);	// 0x3ea00
	void disperse();	// 0x3ec10
	void apply_gravity(vec3_t *velocity, const float &factor);	// 0x3edb0
	void draw_halo(glopp_glob_t *glob);	// 0x3ee50
	void draw_shadow(glopp_glob_t *glob);	// 0x3efb0
	void find_ground(glopp_glob_t *glob);	// 0x3f190
	void random_position(vec3_t *position);	// 0x3f3a0
	void copy_meshes();	// 0x3f4d0
	void copy_mesh(psys_mesh_t *mesh);	// 0x3f510
	glopp_glob_t *add_glob();	// 0x3f670
	void remove_glob(glopp_glob_t *glob);	// 0x3f790
	void move_globs();	// 0x3f7d0
	void damage_touching(const glopp_glob_t *glob);	// 0x3faa0
	float get_radius(const glopp_glob_t *glob);	// 0x3fbd0
	void draw_globs();	// 0x3fbe0
	void draw_glob_mesh(glopp_glob_t *glob);	// 0x3fe00
	void move_glob(glopp_glob_t *glob);	// 0x3ff80
	bool hit_glob(glopp_glob_t *glob, const colldesc_t *desc);	// 0x400c0
	void replicate_glob(const glopp_glob_t *glob);	// 0x402d0
	void shape_glob(glopp_glob_t *glob);	// 0x403d0
	bool spread_glob(glopp_glob_t *glob);	// 0x407a0
	void splatter(const glopp_glob_t *glob, int count);	// 0x409f0
	virtual evalue_def_t *get_evalue_root() { return &evd_replicate; }
	static evalue_def_t evd_type, evd_silent, evd_replicate;
	static evalue_def_t *last_evalue_def() { return &evd_replicate; }
};

#endif
