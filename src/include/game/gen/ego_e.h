// ego: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_EGO_E_H
#define GAME_EGO_E_H
#include "game/gen/class_132820.h"

extern const char *classname_ego;

class ego_e : public class_132820 {	// size 0xd18
public:
	int health_type;	// 0xd14
	ego_e();
	virtual ~ego_e();
	virtual const char *get_classname() { return classname_ego; }
	virtual void edit_init();
	virtual const char *get_default_name() { return classname_ego; }
	virtual void init();
	virtual const char *get_model_name();
	virtual unsigned long get_edit_color() { return 0xffff9999; }
	virtual int pick_up(actor_player_e *player);
	virtual evalue_def_t *get_evalue_root() { return &evd_health_type; }
	static evalue_def_t evd_health_type;
	static evalue_def_t *last_evalue_def() { return &evd_health_type; }
};

#endif
