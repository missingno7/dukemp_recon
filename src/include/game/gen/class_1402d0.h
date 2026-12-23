// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_1402D0_H
#define GAME_CLASS_1402D0_H
#include "game/game.h"

class class_1402d0 : public entity_t {	// size 0x168
public:
	bool start_active;	// 0xe4
	pin_t active;	// 0xe8
	vec3_t shake_offset;	// 0x150, of the camera
	vec3_t shake_rotation;	// 0x15c
	class_1402d0();
	virtual ~class_1402d0();
	virtual evalue_def_t *get_evalue_root() { return &evd_start_active; }
	virtual void init();
	virtual void vf_64();	// slot 64
	virtual void vf_65();	// slot 65
	static evalue_def_t evd_start_active;
	static evalue_def_t *last_evalue_def() { return &evd_start_active; }
};

#endif
