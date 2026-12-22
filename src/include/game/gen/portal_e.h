// portal: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PORTAL_E_H
#define GAME_PORTAL_E_H
#include "game/gen/class_14af50.h"

class portal_e : public class_14af50 {	// size 0x1440
public:
	vec3_t x_axis;	// 0xb04
	vec3_t y_axis;	// 0xb10
	vec3_t z_axis;	// 0xb1c
	int field_b28;	// 0xb28
	int field_b2c;	// 0xb2c
	int field_b30;	// 0xb30
	char world_name[1024];	// 0xb34
	char portal_name[1024];	// 0xf34
	char unk_1334[128];
	axial_t field_13b4;	// 0x13b4
	char unk_1434[12];
	portal_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_portal_name; }
	virtual const char *get_classname() { return "portal"; }
	virtual void pre_init();
	virtual void draw(const vec3_t &);
	virtual void draw_portals(const vec3_t &, bool);
	virtual void update_local_transforms();
	virtual void retransform(axial_t *);
	static evalue_def_t evd_z_axis, evd_y_axis, evd_x_axis, evd_world_name, evd_portal_name;
	static evalue_def_t *last_evalue_def() { return &evd_portal_name; }
};

#endif
