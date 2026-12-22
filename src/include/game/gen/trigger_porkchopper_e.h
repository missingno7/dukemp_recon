// trigger_porkchopper: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_TRIGGER_PORKCHOPPER_E_H
#define GAME_TRIGGER_PORKCHOPPER_E_H
#include "game/game.h"

extern const char *classname_trigger_porkchopper;

class trigger_porkchopper_e : public entity_t {	// size 0x550
public:
	int trigger_type;	// 0xe4
	char track_name[1024];	// 0xe8
	pin_t active;	// 0x4e8
	trigger_porkchopper_e();
	virtual ~trigger_porkchopper_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_track_name; }
	virtual const char *get_classname() { return classname_trigger_porkchopper; }
	virtual const char *get_default_name() { return classname_trigger_porkchopper; }
	virtual void handler();
	virtual void init();
	void sub_18a40();
	static evalue_def_t evd_trigger_type, evd_track_name;
	static evalue_def_t *last_evalue_def() { return &evd_track_name; }
};

#endif
