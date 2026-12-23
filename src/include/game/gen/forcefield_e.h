// forcefield: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_FORCEFIELD_E_H
#define GAME_FORCEFIELD_E_H
#include "game/gen/class_132820.h"

extern const char *classname_forcefield;

class forcefield_e : public class_132820 {	// size 0xd14
public:
	forcefield_e();
	virtual ~forcefield_e();
	virtual const char *get_classname() { return classname_forcefield; }
	virtual const char *get_default_name() { return classname_forcefield; }
	virtual void c_handler();
	virtual void init();
	virtual void set_desc(pickup_desc_t *desc);
	virtual const char *get_model_name() { return "shieldbelt"; }
	virtual unsigned long get_edit_color() { return 0xff663333; }
	virtual int pick_up(actor_player_e *player);
};

#endif
