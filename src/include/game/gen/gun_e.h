// gun: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_GUN_E_H
#define GAME_GUN_E_H
#include "game/gen/class_132820.h"

extern const char *classname_gun;

class gun_e : public class_132820 {	// size 0xd1c
public:
	int gun_type;	// 0xd14
	skmod_anim_data_t *pwrup_animation;	// 0xd18
	gun_e();
	virtual ~gun_e();
	virtual const char *get_classname() { return classname_gun; }
	virtual const char *get_default_name() { return classname_gun; }
	virtual void init();
	virtual void destroy();
	virtual const char *get_model_name();
	virtual unsigned long get_edit_color() { return 0xff0000ff; }
	virtual int pick_up(actor_player_e *player);
	void precache();
	virtual evalue_def_t *get_evalue_root() { return &evd_gun_type; }
	static evalue_def_t evd_gun_type;
	static evalue_def_t *last_evalue_def() { return &evd_gun_type; }
};

#endif
