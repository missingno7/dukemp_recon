// ui_hdl_loadgame: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_LOADGAME_E_H
#define GAME_UI_HDL_LOADGAME_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class game_state_t;

class ui_hdl_loadgame_e : public ui_handler_default_e {	// size 0x1e0
public:
	int first;	// 0x1d4: saved game in the first of the four lines; names of the members are ours
	int count;	// 0x1d8
	game_state_t *games;	// 0x1dc
	ui_hdl_loadgame_e();
	virtual ~ui_hdl_loadgame_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_69();
	virtual void vf_70();
	void sub_a32f0();
	void sub_a3640();
	void read_games();	// 0xa33c0
	void update_games();	// 0xa3670
	void sub_a3ed0(bool force);	// pictures
	void get_awards_text(int index, char *str, int size);	// 0xa40d0
	void get_powers_text(int index, char *str, int size);	// 0xa4370
	void update_arrows();	// 0xa44c0
	void load_selected();	// 0xa45e0
	int get_selected();	// 0xa4630
};

#endif
