// voice_over: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_VOICE_OVER_E_H
#define GAME_VOICE_OVER_E_H
#include "game/game.h"

extern const char *classname_voice_over;

class voice_over_e : public object_e {	// size 0xad8
public:
	char sound[64];	// 0xa14
	float delay;	// 0xa54
	dstring_t subtitle;	// 0xa58
	float subtitle_time;	// 0xa5c
	bool force;	// 0xa60
	int character;	// 0xa64
	bool bad_language;	// 0xa68
	pin_t play;	// 0xa6c
	snd_element_t *field_ad4;	// 0xad4
	voice_over_e();
	virtual ~voice_over_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_bad_language; }
	virtual const char *get_classname() { return classname_voice_over; }
	virtual const char *get_default_name() { return classname_voice_over; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	static evalue_def_t evd_sound, evd_delay, evd_subtitle, evd_subtitle_time, evd_force, evd_character, evd_bad_language;
	static evalue_def_t *last_evalue_def() { return &evd_bad_language; }
};

#endif
