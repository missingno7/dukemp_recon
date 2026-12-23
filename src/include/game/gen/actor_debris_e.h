// actor_debris: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_DEBRIS_E_H
#define GAME_ACTOR_DEBRIS_E_H
#include "game/gen/actor_mover_e.h"
#include "game/particle_system.h"
#include "p3/p3_containers.h"

extern const char *classname_actor_debris;

class actor_debris_e : public actor_mover_e {	// size 0xfb4
public:
	pin_t activate;	// 0xb1c
	pin_t output;	// 0xb84
	bool start_active;	// 0xbec
	bool field_bed;	// 0xbed
	int amount_min;	// 0xbf0
	int amount_max;	// 0xbf4
	float force_multiplier;	// 0xbf8
	float flare_degree;	// 0xbfc
	float field_c00;	// 0xc00
	int number_of_uses;	// 0xc04
	bool field_c08;	// 0xc08
	bool auto_reset;	// 0xc09
	bool field_c0a;	// 0xc0a
	float field_c0c;	// 0xc0c, smallest size of a piece
	float field_c10;	// 0xc10, largest size of a piece
	bool use_gravity;	// 0xc14
	char unk_c15[3];
	int field_c18;	// 0xc18
	bool field_c1c;	// 0xc1c
	char unk_c1d[3];
	float field_c20;	// 0xc20
	bool field_c24;	// 0xc24
	bool field_c25;	// 0xc25
	char unk_c26[2];
	vec3_t field_c28;	// 0xc28, size of the source
	matrix_t box_matrix;	// 0xc34
	vec3_t field_c74;	// 0xc74
	particle_system_t particles;	// 0xc80
	int type;	// 0xf48
	bool field_f4c;	// 0xf4c
	bool field_f4d;	// 0xf4d
	char unk_f4e[2];
	float field_f50;	// 0xf50, time of this step
	float field_f54;	// 0xf54, length of this step
	float field_f58;	// 0xf58
	float delay;	// 0xf5c
	float field_f60;	// 0xf60
	float field_f64;	// 0xf64
	float field_f68;	// 0xf68, the gravity of the map
	float field_f6c;	// 0xf6c
	vec3_t gravity;	// 0xf70
	int field_f7c;	// 0xf7c
	char unk_f80[4];
	int field_f84;	// 0xf84
	float field_f88;	// 0xf88
	float field_f8c;	// 0xf8c
	bool field_f90;	// 0xf90
	char unk_f91[3];
	float radius_squared;	// 0xf94
	vec3_t field_f98;	// 0xf98, position when it was placed
	dstring_t shader_name;	// 0xfa4
	bool use_shader_name;	// 0xfa8
	char unk_fa9[3];
	dstring_t sound_name;	// 0xfac
	snd_element_t *sound;	// 0xfb0
	// the range of one mesh of the source
	void set_mesh_range(psys_mesh_t &mesh, float share)
	{
		mesh.min_size = field_c0c;
		mesh.max_size = field_c10;
		mesh.min_count = (int)(amount_min * share);
		mesh.max_count = (int)(amount_max * share);
	}
	// one mesh of the source with its share of the pieces
	void set_mesh(psys_mesh_t &mesh, const char *shader, const char *path, float share)
	{
		mesh.used = true;
		mesh.item = sub_3e3e0(shader, path);
		set_mesh_range(mesh, share);
	}
	// the number of pieces, at least `least`
	int get_amount(int least)
	{
		int amount = least;
		if (amount_max > amount) {
			amount = amount_max;
		}
		return amount;
	}
	void init_glopp();
	void init_pipe_bomb();
	void init_smoke();
	void init_casing();
	void init_brick();
	void init_metal();
	void init_wood();
	void init_sparks();
	void init_generic();
	void init_cinder_block();
	void init_glass();
	void init_earth();
	void init_robot();
	void set_sound(const char *name);
	float random_fraction(int range, float min);	// the code of actor_gibs_e::random_fraction, folded
	float random_size();
	float random_spin();
	void spawn();
	void precache_type(const char *type, bool all);	// 0x65b20; with all set the type is not used
	void spawn_glopp();
	void spawn_pipe_bomb();
	void spawn_smoke();
	void spawn_casing();
	void spawn_sparks();
	void spawn_generic();	// case 8 calls the same address as the pieces: the linker folded two equal bodies
	void spawn_pieces();
	void spawn_robot();
	void random_position(vec3_t *position);
	double get_time() const { return server->loc_time; }	// existence and name inferred, as in class_12b838
	actor_debris_e();
	virtual ~actor_debris_e();
	virtual const char *get_classname() { return classname_actor_debris; }
	virtual evalue_def_t *get_evalue_root() { return &evd_use_gravity; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return "Selectable_Debris"; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void vf_101(int type, float damage, const damage_source_t *source);
	void sub_655b0(const char *type_name);
	void sub_65780(const char *name, float value);
	void get_position(vec3_t *position);
	void get_radius(float *radius);
	void sub_66250(const char *name);
	void sub_66270(const char *name);
	void sub_662c0(float min, float max);
	static evalue_def_t evd_start_active, evd_type, evd_delay, evd_amount_min, evd_amount_max, evd_number_of_uses, evd_auto_reset, evd_rotation, evd_force_multiplier, evd_flare_degree, evd_use_gravity;
	static evalue_def_t *last_evalue_def() { return &evd_use_gravity; }
};

#endif
