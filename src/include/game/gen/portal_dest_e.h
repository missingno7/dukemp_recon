// portal_dest: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PORTAL_DEST_E_H
#define GAME_PORTAL_DEST_E_H
#include "game/gen/class_14af50.h"

class portal_dest_e : public class_14af50 {	// size 0xb9c
public:
	axial_t field_b04;	// 0xb04
	vec3_t rel_dest;	// 0xb84
	vec3_t dest_rotation;	// 0xb90
	portal_dest_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_dest_rotation; }
	virtual const char *get_classname() { return "portal_dest"; }
	virtual void pre_init();
	virtual void retransform(axial_t *);
	static evalue_def_t evd_rel_dest, evd_dest_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_dest_rotation; }
};

#endif
