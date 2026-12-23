// area_ladder: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_LADDER_E_H
#define GAME_AREA_LADDER_E_H
#include "game/gen/class_1379c8.h"

extern const char *classname_area_ladder;

class area_ladder_e : public class_1379c8 {	// size 0xb00
public:
	int type;	// 0xaf4
	int top_type;	// 0xaf8
	float field_afc;	// 0xafc
	area_ladder_e();
	virtual ~area_ladder_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_top_type; }
	virtual const char *get_classname() { return classname_area_ladder; }
	virtual void edit_init();
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	bool sub_9a360(actor_player_e *player, bool *below_top);
	bool sub_9a460(actor_player_e *player, bool *a2);	// a2 is not used
	virtual const char *get_default_name() { return classname_area_ladder; }
	static evalue_def_t evd_type, evd_top_type;
	static evalue_def_t *last_evalue_def() { return &evd_top_type; }
};

#endif
