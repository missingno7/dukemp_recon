// jetpack: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_JETPACK_E_H
#define GAME_JETPACK_E_H
#include "game/gen/class_132820.h"

extern const char *classname_jetpack;

class jetpack_e : public class_132820 {	// size 0xd14
public:
	jetpack_e();
	virtual ~jetpack_e();
	virtual const char *get_classname() { return classname_jetpack; }
	virtual const char *get_default_name() { return classname_jetpack; }
	virtual void c_handler();
	virtual void init();
	virtual const char *get_model_name() { return "jetpack"; }
	virtual unsigned long get_edit_color() { return 0xff663333; }
	virtual int pick_up(actor_player_e *player);
};

#endif
