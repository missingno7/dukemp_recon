// monst_roach: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_ROACH_E_H
#define GAME_MONST_ROACH_E_H
#include "game/gen/class_12c940.h"

extern const char *classname_monst_roach;

class monst_roach_e : public class_12c940 {	// size 0xf04
public:
	snd_element_t *field_ef0;	// 0xef0
	snd_element_t *field_ef4;	// 0xef4
	snd_element_t *field_ef8;	// 0xef8
	int field_efc;	// 0xefc
	float field_f00;	// 0xf00
	static monst_anim_set_t anims;	// 0x17f8e4
	monst_roach_e();
	virtual ~monst_roach_e();
	virtual const char *get_classname() { return classname_monst_roach; }
	virtual const char *get_default_name() { return classname_monst_roach; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void vf_144();
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual const char *vf_204() { return "roach_anims"; }
	virtual monst_anim_set_t *vf_206() { return &anims; }
};

#endif
