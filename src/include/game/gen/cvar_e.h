// cvar: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CVAR_E_H
#define GAME_CVAR_E_H
#include "game/game.h"

extern const char *classname_cvar;

class cvar_e : public object_e {	// size 0xb50
public:
	dstring_t cvar;	// 0xa14
	pin_t set_value;	// 0xa18
	pin_t get;	// 0xa80
	pin_t get_value;	// 0xae8
	cvar_e();
	virtual ~cvar_e();
	virtual const char *get_classname() { return classname_cvar; }
	virtual const char *get_default_name() { return classname_cvar; }
	virtual void c_handler();
	virtual evalue_def_t *get_evalue_root() { return &evd_cvar; }
	static evalue_def_t evd_cvar;
	static evalue_def_t *last_evalue_def() { return &evd_cvar; }
};

#endif
