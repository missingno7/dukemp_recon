// launcher_entity: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_LAUNCHER_ENTITY_E_H
#define GAME_LAUNCHER_ENTITY_E_H
#include "game/game.h"

extern const char *classname_launcher_entity;

class launcher_entity_e : public object_e {	// size 0xa9c
public:
	dstring_t *launch_list;	// 0xa14
	int launch_list_count;	// 0xa18
	bool all_at_once;	// 0xa1c
	int field_a20;	// 0xa20
	int field_a24;	// 0xa24
	int field_a28;	// 0xa28
	float field_a2c;	// 0xa2c
	pin_t active;	// 0xa30
	int field_a98;	// 0xa98
	launcher_entity_e();
	virtual ~launcher_entity_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_all_at_once; }
	virtual const char *get_classname() { return classname_launcher_entity; }
	virtual const char *get_default_name() { return classname_launcher_entity; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	void sub_afa50();
	static evalue_def_t evd_position, evd_rotation, evd_launch_list, evd_all_at_once;
	static evalue_def_t *last_evalue_def() { return &evd_all_at_once; }
};

#endif
