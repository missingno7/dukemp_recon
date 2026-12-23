// actor_gibs: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders,
// and the other member names are ours too, except those in get_evalue_root's list.
#ifndef GAME_ACTOR_GIBS_E_H
#define GAME_ACTOR_GIBS_E_H
#include "game/gen/actor_mover_e.h"
#include "game/particle_system.h"
#include "p3/p3_evalue.h"

extern const char *classname_actor_gibs;

class actor_gibs_e : public actor_mover_e {	// size 0xf98
public:
	pin_t active;	// 0xb1c
	pin_t output;	// 0xb84
	bool running;	// 0xbec
	bool start_active;	// 0xbed
	int amount_min;	// 0xbf0
	int amount_max;	// 0xbf4
	float force_multiplier;	// 0xbf8
	float flare_degree;	// 0xbfc
	float field_c00;	// 0xc00
	int number_of_uses;	// 0xc04
	bool unlimited;	// 0xc08
	bool auto_reset;	// 0xc09
	bool output_set;	// 0xc0a
	float size_min;	// 0xc0c
	float size_max;	// 0xc10
	bool use_gravity;	// 0xc14
	bool spread;	// 0xc15: the pieces start anywhere in the space
	vec3_t space;	// 0xc18: size of the space where the pieces start
	matrix_t space_matrix;	// 0xc24
	vec3_t space_rotation;	// 0xc64
	particle_system_t particles;	// 0xc70
	bool puss;	// 0xf38
	bool used_up;	// 0xf39
	bool field_f3a;	// 0xf3a
	int type;	// 0xf3c: 0 drops, 1 chunks, 2 duke
	float time;	// 0xf40
	float time_step;	// 0xf44
	float last_time;	// 0xf48
	float delay;	// 0xf4c
	float delay_left;	// 0xf50
	float start_time;	// 0xf54
	float gravity_scale;	// 0xf58
	float field_f5c;	// 0xf5c
	vec3_t gravity;	// 0xf60
	int size_range;	// 0xf6c: in hundredths
	psys_sounds_t sounds;	// 0xf70
	bool visible;	// 0xf84
	float radius_squared;	// 0xf88
	vec3_t center;	// 0xf8c
	actor_gibs_e();
	virtual ~actor_gibs_e();
	virtual const char *get_classname() { return classname_actor_gibs; }
	virtual const char *get_default_name() { return "actor_gibs"; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void vf_101(int type, float damage, const damage_source_t *source);
	void precache();	// 0x6a610
	void init_drops();	// 0x6a680
	void init_chunks();	// 0x6a6e0
	void init_duke();	// 0x6a990
	void emit_drops();	// 0x6ac10
	void emit_chunks();	// 0x6aed0
	float random_fraction(int range, float min);	// 0x6b2b0
	float random_size();	// 0x6b2e0
	void spawn();	// 0x6b4e0
	void get_position(vec3_t *position);
	void get_radius(float *radius);
	void sub_6b5c0(const char *type_name);
	void random_position(vec3_t *position);	// 0x6b610
	void place_puddle();	// 0x6b740
	skmod_model_t *load_model(const char *skin, const char *path);	// 0x3e3e0
	virtual evalue_def_t *get_evalue_root() { return &evd_puss; }
	static evalue_def_t evd_start_active, evd_puss;
	static evalue_def_t *last_evalue_def() { return &evd_puss; }
};

#endif
