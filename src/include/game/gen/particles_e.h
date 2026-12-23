// particles: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PARTICLES_E_H
#define GAME_PARTICLES_E_H
#include "game/game.h"

extern const char *classname_particles;

class particles_e : public particle_e {	// size 0xc68
public:
	float spawn_delay;	// 0xa78, seconds
	float *scale_graph;	// 0xa7c, scale_delta_graph as numbers
	int scale_graph_count;	// 0xa80
	float *alpha_graph;	// 0xa84
	int alpha_graph_count;	// 0xa88
	bool start_active;	// 0xa8c
	bool face_velocity;	// 0xa8d
	bool collide;	// 0xa8e
	float radius;	// 0xa90
	float rate_min;	// 0xa94
	float rate_max;	// 0xa98
	int spawn_min;	// 0xa9c
	int spawn_max;	// 0xaa0
	float life_span_min;	// 0xaa4
	float life_span_max;	// 0xaa8
	vec3_t acceleration_min;	// 0xaac
	vec3_t acceleration_max;	// 0xab8
	vec3_t velocity_dir;	// 0xac4
	float velocity_cone;	// 0xad0
	float velocity_min;	// 0xad4
	float velocity_max;	// 0xad8
	float velocity_cap;	// 0xadc
	int rotation_min;	// 0xae0
	int rotation_max;	// 0xae4
	int spin_min;	// 0xae8
	int spin_max;	// 0xaec
	int scale_min;	// 0xaf0
	int scale_max;	// 0xaf4
	dstring_t scale_delta_graph;	// 0xaf8
	int alpha_min;	// 0xafc
	int alpha_max;	// 0xb00
	dstring_t alpha_delta_graph;	// 0xb04
	int alpha_type;	// 0xb08
	vec3_t color_min;	// 0xb0c
	vec3_t color_max;	// 0xb18
	vec3_t bounds;	// 0xb24
	pin_t active;	// 0xb30
	pin_t rate_scale;	// 0xb98
	pin_t on_spawn;	// 0xc00
	particles_e();
	virtual ~particles_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_bounds; }
	virtual const char *get_classname() { return classname_particles; }
	virtual bool edit_evalue_valid(evalue_def_t *);
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual const char *get_default_name() { return classname_particles; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void vf_95(vec3_t pos, float dt);	// slot 95
	void parse_graph(float **graph, int *count, const char *text);	// 0xf7c70
	float graph_value(float base, float time, float span, const float *graph, int count);	// 0xf85c0
	float random(float min, float max);	// 0xf8650
	int spawn();	// 0xf8680
	static evalue_def_t evd_start_active, evd_x_scale, evd_y_scale, evd_face_velocity, evd_collide, evd_radius, evd_dimensions, evd_rate_min, evd_rate_max, evd_spawn_min, evd_spawn_max, evd_life_span_min, evd_life_span_max, evd_acceleration_min, evd_acceleration_max, evd_velocity_dir, evd_velocity_cone, evd_velocity_min, evd_velocity_max, evd_velocity_cap, evd_rotation_min, evd_rotation_max, evd_spin_min, evd_spin_max, evd_scale_min, evd_scale_max, evd_scale_delta_graph, evd_alpha_min, evd_alpha_max, evd_alpha_delta_graph, evd_alpha_type, evd_color_min, evd_color_max, evd_weight, evd_bounds;
	static evalue_def_t *last_evalue_def() { return &evd_bounds; }
};

#endif
