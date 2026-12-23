// key: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_KEY_E_H
#define GAME_KEY_E_H
#include "game/gen/class_132820.h"

extern const char *classname_key;

class key_e : public class_132820 {	// size 0xd18
public:
	int key_type;	// 0xd14
	key_e();
	virtual ~key_e();
	virtual const char *get_classname() { return classname_key; }
	virtual const char *get_default_name() { return classname_key; }
	virtual void init();
	virtual const char *get_model_name();
	virtual unsigned long get_edit_color() { return 0xffaa6666; }
	virtual int pick_up(actor_player_e *player);
	virtual evalue_def_t *get_evalue_root() { return &evd_key_type; }
	static evalue_def_t evd_key_type;
	static evalue_def_t *last_evalue_def() { return &evd_key_type; }
};

#endif
