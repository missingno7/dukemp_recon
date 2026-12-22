// plainsound: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PLAINSOUND_E_H
#define GAME_PLAINSOUND_E_H
#include "game/gen/plainsound_e_145d18.h"

extern const char *classname_plainsound;

class plainsound_e : public plainsound_e_145d18 {	// size 0xb58
public:
	pin_t volume_ctrl;	// 0xaec
	bool pausable;	// 0xb54
	plainsound_e();
	virtual ~plainsound_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_pausable; }
	virtual const char *get_classname() { return classname_plainsound; }
	virtual const char *get_default_name() { return classname_plainsound; }
	virtual void handler();
	virtual void system();
	virtual void init();
	static evalue_def_t evd_pausable;
	static evalue_def_t *last_evalue_def() { return &evd_pausable; }
};

#endif
