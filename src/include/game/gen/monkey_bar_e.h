// monkey_bar: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONKEY_BAR_E_H
#define GAME_MONKEY_BAR_E_H
#include "game/game.h"

extern const char *classname_monkey_bar;

class monkey_bar_e : public object_e {	// size 0xa64
public:
	vec3_t bar_end;	// 0xa14
	vec3_t bar_curve;	// 0xa20
	vec3_t tangents[2];	// 0xa2c: of the curve at both ends, name ours
	bool tangents_dirty;	// 0xa44: name ours
	bool field_a45;	// 0xa45
	char unk_a46[2];
	float field_a48;	// 0xa48: time of the last use
	vec3_t old_pos;	// 0xa4c: names of these two ours
	vec3_t velocity;	// 0xa58
	monkey_bar_e();
	virtual ~monkey_bar_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_bar_end; }
	virtual const char *get_classname() { return classname_monkey_bar; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_init();
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual const char *get_default_name() { return classname_monkey_bar; }
	virtual void c_handler();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void update_local_transforms();
	virtual void vf_94(vec3_t *start, vec3_t *end);	// slot 94: both ends of the bar
	virtual void vf_95(vec3_t *start, vec3_t *end);	// slot 95: tangents of the curve at both ends
	static evalue_def_t evd_bar_curve, evd_bar_end;
	static evalue_def_t *last_evalue_def() { return &evd_bar_end; }
};

#endif
