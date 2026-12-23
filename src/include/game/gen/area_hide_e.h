// area_hide: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_HIDE_E_H
#define GAME_AREA_HIDE_E_H
#include "game/gen/class_138a88.h"

class actor_player_e;
extern const char *classname_area_hide;

class area_hide_e : public class_138a88 {	// size 0xaf8
public:
	int hide_type;	// 0xaf4
	area_hide_e();
	virtual ~area_hide_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_hide_type; }
	virtual const char *get_classname() { return classname_area_hide; }
	virtual const char *get_default_name() { return classname_area_hide; }
	virtual void vf_111(actor_player_e *player);
	static evalue_def_t evd_hide_type;
	static evalue_def_t *last_evalue_def() { return &evd_hide_type; }
};

#endif
