// nuke: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_NUKE_E_H
#define GAME_NUKE_E_H
#include "game/gen/class_132820.h"

extern const char *classname_nuke;

class nuke_e : public class_132820 {	// size 0xd14
public:
	nuke_e();
	virtual ~nuke_e();
	virtual const char *get_classname() { return classname_nuke; }
	virtual const char *get_default_name() { return classname_nuke; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual const char *get_model_name() { return "nuke"; }
	virtual unsigned long get_edit_color() { return 0xff00ffff; }
	virtual int pick_up(actor_player_e *player);
	virtual void set_alpha(unsigned char alpha);
};

#endif
