// command: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_COMMAND_E_H
#define GAME_COMMAND_E_H
#include "game/game.h"

extern const char *classname_command;

class command_e : public object_e {	// size 0xa80
public:
	dstring_t command;	// 0xa14
	pin_t execute;	// 0xa18
	command_e();
	virtual ~command_e();
	virtual const char *get_classname() { return classname_command; }
	virtual const char *get_default_name() { return classname_command; }
	virtual void c_handler();
	virtual evalue_def_t *get_evalue_root() { return &evd_command; }
	static evalue_def_t evd_command;
	static evalue_def_t *last_evalue_def() { return &evd_command; }
};

#endif
