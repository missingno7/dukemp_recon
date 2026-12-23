// actor_debris: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_DEBRIS_E_H
#define GAME_ACTOR_DEBRIS_E_H
#include "game/gen/actor_mover_e.h"
#include "game/particle_system.h"

extern const char *classname_actor_debris;

class actor_debris_e : public actor_mover_e {	// size 0xfb4
public:
	pin_t activate;	// 0xb1c
	char unk_b84[104];
	bool start_active;	// 0xbec
	int amount_min;	// 0xbf0
	int amount_max;	// 0xbf4
	float force_multiplier;	// 0xbf8
	float flare_degree;	// 0xbfc
	float field_c00;	// 0xc00
	int number_of_uses;	// 0xc04
	bool field_c08;	// 0xc08
	bool auto_reset;	// 0xc09
	float field_c0c;	// 0xc0c
	float field_c10;	// 0xc10
	bool use_gravity;	// 0xc14
	char unk_c15[7];
	bool field_c1c;	// 0xc1c
	char unk_c1d[3];
	float field_c20;	// 0xc20
	bool field_c24;	// 0xc24
	bool field_c25;	// 0xc25
	char unk_c26[2];
	vec3_t field_c28;	// 0xc28, size of the source
	char unk_c34[64];
	vec3_t field_c74;	// 0xc74
	particle_system_t particles;	// 0xc80
	int type;	// 0xf48
	char unk_f4c[1];
	bool field_f4d;	// 0xf4d
	char unk_f4e[10];
	float field_f58;	// 0xf58
	float delay;	// 0xf5c
	int field_f60;	// 0xf60
	float field_f64;	// 0xf64
	float field_f68;	// 0xf68
	float field_f6c;	// 0xf6c
	float field_f70;	// 0xf70
	float field_f74;	// 0xf74
	float field_f78;	// 0xf78
	int field_f7c;	// 0xf7c
	char unk_f80[4];
	int field_f84;	// 0xf84
	int field_f88;	// 0xf88
	int field_f8c;	// 0xf8c
	char unk_f90[4];
	float radius_squared;	// 0xf94
	int field_f98;	// 0xf98
	int field_f9c;	// 0xf9c
	int field_fa0;	// 0xfa0
	char unk_fa4[4];
	bool field_fa8;	// 0xfa8
	char unk_fa9[11];
	actor_debris_e();
	virtual ~actor_debris_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_use_gravity; }
	virtual const char *get_classname() { return classname_actor_debris; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return "Selectable_Debris"; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void vf_101(int type, float damage, const damage_source_t *source);
	void sub_655b0(const char *a1);
	void sub_65780(const char *a1, float a2);
	void get_position(vec3_t *position);
	void get_radius(float *radius);
	void sub_66250(const char *a1);
	void sub_66270(const char *a1);
	void sub_662c0(float a1, float a2);
	static evalue_def_t evd_start_active, evd_type, evd_delay, evd_amount_min, evd_amount_max, evd_number_of_uses, evd_auto_reset, evd_rotation, evd_force_multiplier, evd_flare_degree, evd_use_gravity;
	static evalue_def_t *last_evalue_def() { return &evd_use_gravity; }
};

#endif
