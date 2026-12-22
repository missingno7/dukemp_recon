// juke_box: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_JUKE_BOX_E_178668_H
#define GAME_JUKE_BOX_E_178668_H
#include "game/game.h"

class juke_box_e_178668 : public entity_t {	// size 0x4104
public:
	snd_element_t *music;	// 0xe4
	char music_track[4][4096];	// 0xe8: file names by music scheme
	int volume;	// 0x40e8
	bool play_looped;	// 0x40ec
	float loop_delay;	// 0x40f0
	int music_track_count;	// 0x40f4
	int state;	// 0x40f8: JUKE_...
	float waited;	// 0x40fc: seconds since the end of the track
	int scheme;	// 0x4100: value of s_music_scheme
	juke_box_e_178668();
	virtual ~juke_box_e_178668();
	virtual evalue_def_t *get_evalue_root() { return &evd_loop_delay; }
	virtual const char *get_classname() { return "juke_box"; }
	virtual const char *get_default_name() { return "juke_box"; }
	virtual void handler();
	virtual void system();
	virtual void init();
	static evalue_def_t evd_music_track, evd_volume, evd_play_looped, evd_loop_delay;
	static evalue_def_t *last_evalue_def() { return &evd_loop_delay; }
};

#endif
