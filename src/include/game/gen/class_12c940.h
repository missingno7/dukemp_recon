// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12C940_H
#define GAME_CLASS_12C940_H
#include "game/gen/class_12bbc0.h"

extern const char *classname_actor_gibs;

class class_12c940 : public class_12bbc0 {	// size 0xef0
public:
	float sound_time;	// 0xee0, of the next sound
	snd_element_t *sound;	// 0xee4
	const char *sound_name;	// 0xee8
	int morph_target_level;	// 0xeec
	class_12c940();
	virtual ~class_12c940();
	virtual evalue_def_t *get_evalue_root() { return &evd_morph_target_level; }
	virtual void init();
	virtual void destroy();
	virtual void touch(colldesc_t *desc) { class_137378::touch(desc); }
	virtual void vf_144();
	virtual void vf_149();
	virtual vec3_t vf_184(int index);
	virtual void vf_194(bool gib);
	void sub_37a70(const char *name, int min, int max);	// plays the sound every min to max seconds
	static evalue_def_t evd_morph_target_level;
	static evalue_def_t *last_evalue_def() { return &evd_morph_target_level; }
};

#endif
