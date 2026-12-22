// trigger_queenroach: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_TRIGGER_QUEENROACH_E_H
#define GAME_TRIGGER_QUEENROACH_E_H
#include "game/game.h"

extern const char *classname_trigger_queenroach;

class trigger_queenroach_e : public entity_t {	// size 0x550
public:
	int trigger_type;	// 0xe4
	char track_name[1024];	// 0xe8
	pin_t active;	// 0x4e8
	trigger_queenroach_e();
	virtual ~trigger_queenroach_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_track_name; }
	virtual const char *get_classname() { return classname_trigger_queenroach; }
	virtual const char *get_default_name() { return classname_trigger_queenroach; }
	virtual void handler();
	virtual void init();
	void sub_18d90();
	static evalue_def_t evd_trigger_type, evd_track_name;
	static evalue_def_t *last_evalue_def() { return &evd_track_name; }
};

#endif
