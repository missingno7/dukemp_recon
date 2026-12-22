// wave_effector: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_WAVE_EFFECTOR_E_H
#define GAME_WAVE_EFFECTOR_E_H
#include "game/gen/class_145ea0.h"

extern const char *classname_wave_effector;

class wave_effector_e : public class_145ea0 {	// size 0xd00
public:
	char unk_b08[504];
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
	static evalue_def_t evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
