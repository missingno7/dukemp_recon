// particle_damage: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PARTICLE_DAMAGE_E_H
#define GAME_PARTICLE_DAMAGE_E_H
#include "game/game.h"

extern const char *classname_particle_damage;

class particle_damage_e : public particle_e {	// size 0xaa4
public:
	dstring_t sound;	// 0xa78
	dstring_t *spray_decal;	// 0xa7c
	unsigned int spray_decal_count;	// 0xa80
	bool face_velocity;	// 0xa84
	bool smoke;	// 0xa85
	float scale;	// 0xa88
	int min;	// 0xa8c
	int max;	// 0xa90
	vec3_t color;	// 0xa94
	snd_element_t *sound_element;	// 0xaa0
	particle_damage_e();
	virtual ~particle_damage_e();
	virtual const char *get_classname() { return classname_particle_damage; }
	virtual const char *get_default_name() { return classname_particle_damage; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	void spray();
	virtual evalue_def_t *get_evalue_root() { return &evd_color; }
	static evalue_def_t evd_sound, evd_spray_decal, evd_face_velocity, evd_smoke, evd_scale, evd_min, evd_max, evd_color;
	static evalue_def_t *last_evalue_def() { return &evd_color; }
};

#endif
