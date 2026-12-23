// ui_hdl_part_end: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_PART_END_E_H
#define GAME_UI_HDL_PART_END_E_H
#include "game/gen/ui_handler_default_e.h"
#include "game/player_stats.h"

class ui_view_e;
class end_part_e;
class def_obj_t;
enum {	// sounds, names ours
	PE_COUNT,
	PE_NOT_ALL,
	PE_GOT_ALL,
	PE_EVERYTHING
};

// One line of the results. Names ours.
struct result_count_t {	// size 0xc
	float shown;	// 0x0
	float found;	// 0x4
	float total;	// 0x8
};

class ui_hdl_part_end_e : public ui_handler_default_e {	// size 0x3b0
public:
	end_part_e *end_part;	// 0x1d4
	int state;	// 0x1d8: 1 waits, 2 counts, 3 done, 4 shows the story; names of the members are ours
	bool last_part;	// 0x1dc
	bool have_story;	// 0x1dd
	int episode;	// 0x1e0
	int part;	// 0x1e4
	int step;	// 0x1e8: line that counts, -1 all at once
	int ticks;	// 0x1ec
	def_obj_t *episode_def;	// 0x1f0
	snd_element_t *sounds[4];	// 0x1f4: PE_...
	int buttons[16];	// 0x204
	player_stats_t stats;	// 0x244
	float delay;	// 0x3a0: seconds before the count
	float next_time;	// 0x3a4
	int unk_3a8;	// 0x3a8
	float end_time;	// 0x3ac
	ui_hdl_part_end_e();
	virtual ~ui_hdl_part_end_e();
	virtual void handler();
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
	virtual void vf_76();	// slot 76
	virtual void vf_77();	// slot 77
	virtual void vf_78();	// slot 78
	virtual void vf_79();	// slot 79
	virtual void vf_80(const char *story);	// slot 80
	virtual void vf_81(const player_stats_t *s);	// slot 81
	virtual void vf_82(float seconds);	// slot 82
	virtual void vf_83(end_part_e *sender);	// slot 83
	virtual int vf_84(int episode, int part, def_obj_t *def, int step, int ticks);	// slot 84
};

#endif
