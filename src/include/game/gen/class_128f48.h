// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_128F48_H
#define GAME_CLASS_128F48_H
#include "game/gen/class_12c288.h"
#include "game/gen/particles_e.h"

extern const char *classname_monst_gloppoid1;
extern const char *classname_monst_gloppoid2;

class class_128f48 : public class_12c288 {	// size 0xf14
public:
	float pass_dist;	// 0xef0, how far behind the player a pass ends
	float charge;	// 0xef4, from being hit with glopp; decays
	float last_dist;	// 0xef8, squared, to the destination
	float next_pass_time;	// 0xefc
	bool pass_blocked;	// 0xf00
	bool passing;	// 0xf01
	bool visiting;	// 0xf02, on the way to a player it has noticed
	bool visited;	// 0xf03
	bool charged;	// 0xf04
	snd_element_t *ambient_sound;	// 0xf08
	snd_element_t *attack_sound;	// 0xf0c
	particles_e *drool;	// 0xf10
	static monst_anim_set_t anims;	// 0x17f640
	class_128f48();
	virtual ~class_128f48();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void vf_107(double time, unsigned char type);
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_153();
	virtual void vf_154();
	virtual bool vf_157();
	virtual bool vf_158(const vec3_t &point);
	virtual void vf_166();
	virtual void vf_170();
	virtual void vf_186();
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual void vf_199(int anim);
	virtual void vf_201(int anim);
	virtual const char *vf_204() { return "gloppoid_anims"; }
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206() { return &anims; }
	void sub_1fe90();
	void sub_20130();
	void sub_20630();
	void sub_206b0();
};

#endif
