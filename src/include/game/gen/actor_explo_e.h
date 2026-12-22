// actor_explo: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_EXPLO_E_H
#define GAME_ACTOR_EXPLO_E_H
#include "game/gen/actor_mover_e.h"

extern const char *classname_actor_explo;
extern const char *classname_actor_proj_explo;
extern const char *classname_explo_effect1;
extern const char *classname_sprite_explosion;

class actor_explo_e : public actor_mover_e {	// size 0xc54
public:
	bool field_b1c;	// 0xb1c
	bool field_b1d;	// 0xb1d
	bool start_active;	// 0xb1e
	pin_t field_b20;	// 0xb20
	pin_t field_b88;	// 0xb88
	char unk_bf0[16];
	object_e *field_c00;	// 0xc00
	float field_c04;	// 0xc04
	float field_c08;	// 0xc08
	int field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	int field_c14;	// 0xc14
	int field_c18;	// 0xc18
	char unk_c1c[12];
	float damage_amount;	// 0xc28
	float damage_radius;	// 0xc2c
	char unk_c30[8];
	bool field_c38;	// 0xc38
	int explosion_type;	// 0xc3c
	int field_c40;	// 0xc40
	float field_c44;	// 0xc44
	float field_c48;	// 0xc48
	float explosion_delay;	// 0xc4c
	float field_c50;	// 0xc50
	actor_explo_e();
	virtual ~actor_explo_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_damage_radius; }
	virtual const char *get_classname() { return classname_actor_explo; }
	virtual const char *get_default_name() { return classname_actor_explo; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void vf_131(int a1);	// slot 131
	virtual void vf_132(const char *a1);	// slot 132
	virtual void vf_133(int a1);	// slot 133
	void sub_66b20();
	void sub_66d20();
	void sub_66d90();
	void sub_66e50();
	void sub_67090();
	void sub_671b0();
	void sub_675e0();
	static evalue_def_t evd_start_active, evd_explosion_type, evd_explosion_delay, evd_damage_amount, evd_damage_radius;
	static evalue_def_t *last_evalue_def() { return &evd_damage_radius; }
};

#endif
