// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_129970_H
#define GAME_CLASS_129970_H
#include "game/gen/class_12c288.h"
#include "game/gen/free_light_e.h"
#include "game/gen/lens_flare_e.h"
#include "game/gen/particles_e.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;

class class_129970 : public class_12c288 {	// size 0xf54
public:
	char unk_ef0[4];
	snd_element_t *click_sound;	// 0xef4
	snd_element_t *idle_sound;	// 0xef8
	snd_element_t *attack_sound;	// 0xefc
	float next_click_time;	// 0xf00
	float idle_rate;	// 0xf04
	float height_factor;	// 0xf08
	free_light_e *flash_light;	// 0xf0c
	float flash_time;	// 0xf10
	float flash_duration;	// 0xf14
	int flash_state;	// 0xf18, 1: due, 2: fading, 3 to 5: waiting
	vec3_t flash_position;	// 0xf1c
	vec3_t field_f28;	// 0xf28
	float frame_time;	// 0xf34
	float click_delay;	// 0xf38
	int field_f3c;	// 0xf3c
	particles_e *trail;	// 0xf40
	int eye_part;	// 0xf44
	lens_flare_e *flare;	// 0xf48
	short eye_state;	// 0xf4c
	bool has_flare;	// 0xf4e
	bool field_f4f;	// 0xf4f
	bool avoiding;	// 0xf50
	bool noticed;	// 0xf51
	static monst_anim_set_t anims;	// 0x17f664
	class_129970();
	virtual ~class_129970();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void vf_106(unsigned char message);
	virtual void vf_107(double time, unsigned char type);
	virtual void vf_147();
	virtual void vf_149();
	virtual void vf_150();
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_154();
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual const char *vf_204() { return "hovermech_anims"; }
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206() { return &anims; }
	void sub_223c0();
	void sub_226d0(bool on);
	void sub_22850();
	void sub_228e0();
	void sub_22b80();
	void sub_22c70(const vec3_t &position, const vec3_t &rotation);
};

#endif
