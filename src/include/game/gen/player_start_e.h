// player_start: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PLAYER_START_E_H
#define GAME_PLAYER_START_E_H
#include "game/game.h"

extern const char *classname_player_start;

class player_start_e : public object_e {	// size 0xae4
public:
	pin_t utilized;	// 0xa14
	pin_t ready;	// 0xa7c
	player_start_e();
	virtual ~player_start_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_rotation; }
	virtual const char *get_classname() { return classname_player_start; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_player_start; }
	virtual void draw(const vec3_t &);
	virtual void vf_94();	// slot 94
	virtual void vf_95();	// slot 95
	static evalue_def_t evd_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_rotation; }
};

#endif
