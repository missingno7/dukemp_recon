// help_area: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_HELP_AREA_E_H
#define GAME_HELP_AREA_E_H
#include "game/gen/class_138a88.h"

class actor_player_e;
extern const char *classname_help_area;

class help_area_e : public class_138a88 {	// size 0x100c
public:
	char message[256];	// 0xaf4
	int hint_level;	// 0xbf4
	float display_time;	// 0xbf8
	bool show_multiple;	// 0xbfc
	bool pause_game;	// 0xbfd
	bool showing;	// 0xbfe, name ours
	bool shown;	// 0xbff, name ours
	bool ready;	// 0xc00: the player has left the area, name ours
	float time;	// 0xc04, name ours
	float impulses[256];	// 0xc08: input values, name ours
	float start_time;	// 0x1008, name ours
	help_area_e();
	virtual ~help_area_e();
	virtual const char *get_classname() { return classname_help_area; }
	virtual const char *get_default_name() { return classname_help_area; }
	virtual void handler();
	virtual void system();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_111(actor_player_e *player);
	void sub_99c20();
	virtual evalue_def_t *get_evalue_root() { return &evd_pause_game; }
	static evalue_def_t evd_message, evd_hint_level, evd_show_multiple, evd_display_time, evd_pause_game;
	static evalue_def_t *last_evalue_def() { return &evd_pause_game; }
};

#endif
