// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_145EA0_H
#define GAME_CLASS_145EA0_H
#include "game/gen/map_e.h"

class class_145ea0 : public map_e {	// size 0xb08
public:
	bool outside_lit;	// 0xb04
	class_145ea0();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual void pre_init();
	static evalue_def_t evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
