// barrel: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BARREL_E_H
#define GAME_BARREL_E_H
#include "game/gen/class_134af0.h"

class free_light_e;

extern const char *classname_barrel;

class barrel_e : public class_134af0 {	// size 0xc8c
public:
	free_light_e *light;	// 0xc84: the flames of the burning barrel
	float flicker_time;	// 0xc88
	barrel_e();
	virtual ~barrel_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_barrel_type; }
	virtual const char *get_classname() { return classname_barrel; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_init();
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual const char *get_default_name() { return classname_barrel; }
	virtual void handler();
	virtual void init();
	virtual void vf_144();
	static evalue_def_t evd_barrel_type;
	static evalue_def_t *last_evalue_def() { return &evd_barrel_type; }
};

#endif
