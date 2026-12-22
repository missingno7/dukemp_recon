// fader_entity: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_FADER_ENTITY_E_H
#define GAME_FADER_ENTITY_E_H
#include "game/gen/class_145ea0.h"

extern const char *classname_fader_entity;

class fader_entity_e : public class_145ea0 {	// size 0xb8c
public:
	float fade_time;	// 0xb08
	int min_trans;	// 0xb0c
	int max_trans;	// 0xb10
	bool start_active;	// 0xb14
	int alpha_mask;	// 0xb18
	pin_t active;	// 0xb1c
	float alpha;	// 0xb84
	int fading;	// 0xb88
	fader_entity_e();
	virtual ~fader_entity_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual const char *get_classname() { return classname_fader_entity; }
	virtual const char *get_default_name() { return classname_fader_entity; }
	virtual void handler();
	virtual void init();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_103(mesh_t *mesh, rpacket_t *packet);
	virtual void vf_105(unsigned int index, mesh_t *mesh, c_item_t *shader_item);
	static evalue_def_t evd_fade_time, evd_min_trans, evd_max_trans, evd_start_active, evd_alpha_mask, evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
