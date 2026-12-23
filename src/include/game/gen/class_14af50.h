// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_14AF50_H
#define GAME_CLASS_14AF50_H
#include "game/game.h"

class class_14af50 : public entry_point_e {	// size 0xb04
public:
	entity_proc_t *world_server;	// 0xb00, world of its own
	class_14af50();
	virtual ~class_14af50();
	virtual evalue_def_t *get_evalue_root() { return &evd_position; }
	virtual void pre_init();
	static evalue_def_t evd_position;
	static evalue_def_t *last_evalue_def() { return &evd_position; }
};

#endif
