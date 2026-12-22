// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12AAB0_H
#define GAME_CLASS_12AAB0_H
#include "game/gen/class_12bbc0.h"

class class_12aab0 : public class_12bbc0 {	// size 0xeec
public:
	snd_element_t *field_ee0;	// 0xee0
	snd_element_t *field_ee4;	// 0xee4
	snd_element_t *field_ee8;	// 0xee8
	class_12aab0();
	virtual ~class_12aab0();
	virtual const char *get_default_name();
	virtual void init();
	virtual void destroy();
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void set_alpha(float a1);
	virtual void vf_144();
	virtual void vf_152();
	virtual void vf_186();
	virtual void vf_192(bool a1, bool a2, int a3, int a4);
	virtual const char *vf_204();
	virtual monst_anim_set_t *vf_206();
	int sub_28b70();
};

#endif
