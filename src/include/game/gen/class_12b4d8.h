// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12B4D8_H
#define GAME_CLASS_12B4D8_H
#include "game/gen/class_12bbc0.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;

struct mech_event_t {	// size 0xc
	bool active;	// 0x0
	int type;	// 0x4, 0: step, 1: last step, 2: charge, 3: fall
	float time;	// 0x8
};

class class_12b4d8 : public class_12bbc0 {	// size 0xf60
public:
	snd_element_t *attack_sound;	// 0xee0
	snd_element_t *walk_sound1;	// 0xee4
	snd_element_t *walk_sound2;	// 0xee8
	snd_element_t *walk_sound1b;	// 0xeec
	snd_element_t *walk_sound2b;	// 0xef0
	snd_element_t *fall_sound;	// 0xef4
	float walk_step2;	// 0xef8, times of the steps in the animations
	float run_step2;	// 0xefc
	float turn_step2;	// 0xf00
	float walk_step1;	// 0xf04
	float run_step1;	// 0xf08
	float turn_step1;	// 0xf0c
	bool left_foot;	// 0xf10
	bool charging;	// 0xf11
	int field_f14;	// 0xf14
	bool alert_shown;	// 0xf18
	mech_event_t events[5];	// 0xf1c
	float advance_time;	// 0xf58
	int advance_state;	// 0xf5c, 1: waits, 2: advances
	class_12b4d8();
	virtual ~class_12b4d8();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void vf_101(int type, float damage, const damage_source_t *source);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void vf_104(entity_t *entity);
	virtual void vf_152();
	virtual void vf_186();
	virtual void vf_188();
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual void vf_199(int anim);
	virtual void vf_201(int anim);
	virtual const char *vf_204() { return "securitymech_anims"; }
	virtual monst_anim_set_t *vf_206() { return &anims; }
	void sub_2ab60(float delay, int type);	// adds an event
	int sub_2abb0();	// a free event
	void sub_2abd0(float now);	// runs the events that are due
	void sub_2ac10(bool keep_step);	// clears the events
	void sub_2ac80(int type);	// runs an event
	void sub_2add0();	// a step
	static monst_anim_set_t anims;	// 0x17f6f4
};

#endif
