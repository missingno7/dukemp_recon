// key_hole: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_KEY_HOLE_E_H
#define GAME_KEY_HOLE_E_H
#include "game/gen/activated_item_e.h"

extern const char *classname_key_hole;

class key_hole_e : public activated_item_e {	// size 0xe18
public:
	int key_type;	// 0xda0
	int bombs_required;	// 0xda4
	pin_t output;	// 0xda8
	snd_element_t *field_e10;	// 0xe10
	snd_element_t *field_e14;	// 0xe14
	key_hole_e();
	virtual ~key_hole_e();
	virtual const char *get_classname() { return classname_key_hole; }
	virtual const char *get_default_name() { return classname_key_hole; }
	virtual evalue_def_t *get_evalue_root() { return &evd_bombs_required; }
	virtual void init();
	virtual void destroy();
	virtual void vf_129(entity_t *user);
	static evalue_def_t evd_key_type, evd_bombs_required;
	static evalue_def_t *last_evalue_def() { return &evd_bombs_required; }
};

#endif
