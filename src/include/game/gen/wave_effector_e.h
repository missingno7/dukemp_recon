// wave_effector: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_WAVE_EFFECTOR_E_H
#define GAME_WAVE_EFFECTOR_E_H
#include "game/gen/class_145ea0.h"
#include "game/wave_set.h"

extern const char *classname_wave_effector;

class wave_effector_e : public class_145ea0 {	// size 0xd00
public:
	float *wave_amplitude;	// 0xb08
	int wave_count;	// 0xb0c
	float *wave_frequency;	// 0xb10
	int wave_frequency_count;	// 0xb14
	float *wave_length;	// 0xb18
	int wave_length_count;	// 0xb1c
	float *wave_phase;	// 0xb20
	unsigned int wave_phase_count;	// 0xb24
	int *axis;	// 0xb28
	int axis_count;	// 0xb2c
	vec3_t **vertices;	// 0xb30: of every mesh, before the waves move them
	wave_set_t waves;	// 0xb34
	bool *visible;	// 0xcfc: of every mesh, set by draw
	wave_effector_e();
	virtual ~wave_effector_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual const char *get_classname() { return classname_wave_effector; }
	virtual const char *get_default_name() { return classname_wave_effector; }
	virtual void handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void vf_103(mesh_t *mesh, rpacket_t *packet);
	static evalue_def_t evd_wave_amplitude, evd_wave_frequency, evd_wave_length, evd_wave_phase, evd_axis, evd_outside_lit, evd_waves;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
