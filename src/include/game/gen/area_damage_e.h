// area_damage: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_DAMAGE_E_H
#define GAME_AREA_DAMAGE_E_H
#include "game/gen/class_1379c8.h"

extern const char *classname_area_damage;

class area_damage_e : public class_1379c8 {	// size 0xb14
public:
	float damage_;	// 0xaf4
	float pulse_rate;	// 0xaf8
	int damage_target;	// 0xafc
	int damage_type;	// 0xb00
	bool mechnuke_target;	// 0xb04
	float field_b08;	// 0xb08
	bool field_b0c;	// 0xb0c
	bool field_b0d;	// 0xb0d
	entity_t *field_b10;	// 0xb10
	area_damage_e();
	virtual ~area_damage_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_mechnuke_target; }
	virtual const char *get_classname() { return classname_area_damage; }
	virtual const char *get_default_name() { return classname_area_damage; }
	virtual void handler();
	virtual void init();
	virtual void vf_112();	// slot 112
	static evalue_def_t evd_damage, evd_pulse_rate, evd_damage_type, evd_damage_target, evd_mechnuke_target;
	static evalue_def_t *last_evalue_def() { return &evd_mechnuke_target; }
};

#endif
