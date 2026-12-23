// ui_hdl_episode: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_EPISODE_E_H
#define GAME_UI_HDL_EPISODE_E_H
#include "game/gen/ui_handler_default_e.h"
#include "game/game_state.h"

enum {	// state of a part of an episode, names ours
	EPS_LOCKED,
	EPS_CLOSED,
	EPS_OPEN,
	EPS_FINISHED
};

class ui_hdl_episode_e : public ui_handler_default_e {	// size 0x2aa64
public:
	int field_1d4;	// 0x1d4
	int field_1d8;	// 0x1d8
	int part_count;	// 0x1dc: parts of all episodes
	int choice;	// 0x1e0: identifier of the chosen part, the first one has 10
	bool field_1e4;	// 0x1e4
	game_state_t state;	// 0x1e8
	ui_hdl_episode_e();
	virtual ~ui_hdl_episode_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual void vf_70();
	virtual void vf_71();
	virtual bool vf_75();
	void sub_9fc30();	// buttons of the skills
	void sub_9fd20();	// buttons of the parts
	void sub_a01f0(int id);	// choose a part
	void sub_a04c0(int *episode, int *part);	// the choice
	int sub_a0540(int episode, int part);	// EPS_..., of the choice when negative
	void sub_a0660();	// texts for the choice
};

#endif
