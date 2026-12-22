// platform_entity: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PLATFORM_ENTITY_E_H
#define GAME_PLATFORM_ENTITY_E_H
#include "game/gen/class_145ea0.h"

extern const char *classname_platform_entity;

class platform_entity_e : public class_145ea0 {	// size 0xbb0
public:
	float destroy_time;	// 0xb08
	float repair_time;	// 0xb0c
	int fade_to;	// 0xb10
	bool drop_;	// 0xb14
	bool disappear;	// 0xb15
	bool start_active;	// 0xb16
	pin_t active;	// 0xb18
	int field_b80;	// 0xb80
	char unk_b84[4];
	double field_b88;	// 0xb88
	bool field_b90;	// 0xb90
	int field_b94;	// 0xb94
	int field_b98;	// 0xb98
	int field_b9c;	// 0xb9c
	int field_ba0;	// 0xba0
	int field_ba4;	// 0xba4
	int field_ba8;	// 0xba8
	bool field_bac;	// 0xbac
	platform_entity_e();
	virtual ~platform_entity_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual const char *get_classname() { return classname_platform_entity; }
	virtual const char *get_default_name() { return classname_platform_entity; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void update_local_transforms();
	virtual void touch(colldesc_t *);
	virtual void damage(object_e *, float);
	void sub_c1870();
	void sub_c18e0(int a1);
	void sub_c1b40();
	static evalue_def_t evd_start_active, evd_destroy_time, evd_fade_to, evd_drop, evd_disappear, evd_repair_time, evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
