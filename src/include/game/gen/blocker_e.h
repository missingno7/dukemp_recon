// blocker: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BLOCKER_E_H
#define GAME_BLOCKER_E_H
#include "game/gen/class_145ea0.h"

extern const char *classname_blocker;

class blocker_e : public class_145ea0 {	// size 0xb74
public:
	bool start_active;	// 0xb08
	bool invisible;	// 0xb09
	bool creatures_only;	// 0xb0a
	bool player_only;	// 0xb0b
	pin_t active;	// 0xb0c
	blocker_e();
	virtual ~blocker_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_active; }
	virtual const char *get_classname() { return classname_blocker; }
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual const char *get_default_name() { return classname_blocker; }
	virtual void handler();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_invisible, evd_creatures_only, evd_player_only, evd_start_active;
	static evalue_def_t *last_evalue_def() { return &evd_start_active; }
};

#endif
