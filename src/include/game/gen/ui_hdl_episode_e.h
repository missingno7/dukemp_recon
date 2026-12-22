// ui_hdl_episode: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_EPISODE_E_H
#define GAME_UI_HDL_EPISODE_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_hdl_episode_e : public ui_handler_default_e {	// size 0x2aa64
public:
	char unk_1d4[174224];
	ui_hdl_episode_e();
	virtual ~ui_hdl_episode_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *a3, void *a4);
	virtual void vf_70();
	virtual void vf_71();
	virtual bool vf_75();
	void sub_9fd20();
	void sub_a01f0(int a1);
	void sub_a04c0(int a1, int a2);
	int sub_a0540(int a1, int a2);
	void sub_a0660();
};

#endif
