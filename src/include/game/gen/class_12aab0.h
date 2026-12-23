// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12AAB0_H
#define GAME_CLASS_12AAB0_H
#include "game/gen/class_12bbc0.h"

class actor_proj_glopp_e;

class class_12aab0 : public class_12bbc0 {	// size 0xeec
public:
	snd_element_t *hiss_sound1;	// 0xee0
	snd_element_t *hiss_sound2;	// 0xee4
	snd_element_t *spit_sound;	// 0xee8
	class_12aab0();
	virtual ~class_12aab0();
	virtual const char *get_default_name() = 0;
	virtual void init();
	virtual void destroy();
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void set_alpha(float alpha);
	virtual void vf_144();
	virtual void vf_152();
	virtual void vf_186();
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual const char *vf_204() { return "roachoid_anims"; }
	virtual monst_anim_set_t *vf_206() { return &anims; }
	actor_proj_glopp_e *sub_28b70();	// spits
	static monst_anim_set_t anims;	// 0x17f6d0
};

#endif
