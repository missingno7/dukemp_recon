// actor_gibs: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_GIBS_E_H
#define GAME_ACTOR_GIBS_E_H
#include "game/gen/actor_mover_e.h"
#include "game/particle_system.h"

extern const char *classname_actor_gibs;

class actor_gibs_e : public actor_mover_e {	// size 0xf98
public:
	char unk_b1c[208];
	bool field_bec;	// 0xbec
	bool start_active;	// 0xbed
	char unk_bee[2];
	int field_bf0;	// 0xbf0
	int field_bf4;	// 0xbf4
	float field_bf8;	// 0xbf8
	float field_bfc;	// 0xbfc
	char unk_c00[4];
	int field_c04;	// 0xc04
	bool field_c08;	// 0xc08
	float field_c0c;	// 0xc0c
	float field_c10;	// 0xc10
	char unk_c14[1];
	bool field_c15;	// 0xc15
	vec3_t field_c18;	// 0xc18: size of the space where the pieces start
	char unk_c24[76];
	particle_system_t particles;	// 0xc70
	bool puss;	// 0xf38
	char unk_f39[1];
	bool field_f3a;	// 0xf3a
	int field_f3c;	// 0xf3c
	char unk_f40[8];
	float field_f48;	// 0xf48
	int field_f4c;	// 0xf4c
	int field_f50;	// 0xf50
	float field_f54;	// 0xf54
	float field_f58;	// 0xf58
	float field_f5c;	// 0xf5c
	float field_f60;	// 0xf60
	float field_f64;	// 0xf64
	float field_f68;	// 0xf68
	int field_f6c;	// 0xf6c
	char unk_f70[24];
	float radius_squared;	// 0xf88
	int field_f8c;	// 0xf8c
	int field_f90;	// 0xf90
	int field_f94;	// 0xf94
	actor_gibs_e();
	virtual ~actor_gibs_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_puss; }
	virtual const char *get_classname() { return classname_actor_gibs; }
	virtual const char *get_default_name() { return "actor_gibs"; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void vf_101(int type, float damage, const damage_source_t *source);
	void sub_6a680();
	void sub_6a6e0();
	void sub_6a990();
	void get_position(vec3_t *position);
	void get_radius(float *radius);
	void sub_6b5c0(const char *a1);
	static evalue_def_t evd_start_active, evd_puss;
	static evalue_def_t *last_evalue_def() { return &evd_puss; }
};

#endif
