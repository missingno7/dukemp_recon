// end_part: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_END_PART_E_H
#define GAME_END_PART_E_H
#include "game/game.h"

extern const char *classname_end_part;

class end_part_e : public object_e {	// size 0xb44
public:
	dstring_t background_map;	// 0xa14
	dstring_t background_cam;	// 0xa18
	char story_file[64];	// 0xa1c
	float stats_delay;	// 0xa5c
	float fade_time;	// 0xa60
	pin_t activate;	// 0xa64
	pin_t finished;	// 0xacc
	entity_proc_t *background;	// 0xb34: world of background_map, name ours
	entity_t *old_view;	// 0xb38: object that the camera followed before, name ours
	float fade_left;	// 0xb3c: negative: no fade, name ours
	bool shown;	// 0xb40: name ours
	end_part_e();
	virtual ~end_part_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_background_cam; }
	virtual const char *get_classname() { return classname_end_part; }
	virtual const char *get_default_name() { return classname_end_part; }
	virtual void handler();
	virtual void destroy();
	virtual void pre_draw();
	void sub_ad290();	// 0xad290: shows the results
	void sub_acef0();	// 0xacef0: takes over the results of the part
	static evalue_def_t evd_story_file, evd_stats_delay, evd_fade_time, evd_background_map, evd_background_cam;
	static evalue_def_t *last_evalue_def() { return &evd_background_cam; }
};

#endif
