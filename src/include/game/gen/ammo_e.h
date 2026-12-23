// ammo: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AMMO_E_H
#define GAME_AMMO_E_H
#include "game/gen/class_132820.h"

extern const char *classname_ammo;

class ammo_e : public class_132820 {	// size 0xd20
public:
	int ammo_type;	// 0xd14
	snd_element_t *full_sound;	// 0xd18
	bool full_told;	// 0xd1c
	ammo_e();
	virtual ~ammo_e();
	virtual const char *get_classname() { return classname_ammo; }
	virtual const char *get_default_name() { return classname_ammo; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual const char *get_model_name();
	virtual unsigned long get_edit_color() { return 0xff3366ff; }
	virtual int pick_up(actor_player_e *player);
	void precache();
	virtual evalue_def_t *get_evalue_root() { return &evd_ammo_type; }
	static evalue_def_t evd_ammo_type;
	static evalue_def_t *last_evalue_def() { return &evd_ammo_type; }
};

#endif
