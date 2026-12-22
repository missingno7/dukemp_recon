// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_138490_H
#define GAME_CLASS_138490_H
#include "game/gen/class_1379c8.h"

class class_138490 : public class_1379c8 {	// size 0xaf8
public:
	int camera_trans;	// 0xaf4
	class_138490();
	virtual ~class_138490();
	virtual evalue_def_t *get_evalue_root() { return &evd_camera_trans; }
	virtual void vf_112() = 0;	// slot 112
	virtual void vf_113() = 0;	// slot 113
	virtual void vf_114() = 0;	// slot 114
	virtual void vf_115() = 0;	// slot 115
	virtual void vf_116() = 0;	// slot 116
	virtual void vf_117() = 0;	// slot 117
	virtual void vf_118() = 0;	// slot 118
	virtual void vf_119() = 0;	// slot 119
	virtual void vf_120() = 0;	// slot 120
	virtual void vf_121() = 0;	// slot 121
	virtual void vf_122() = 0;	// slot 122
	virtual void vf_123() = 0;	// slot 123
	static evalue_def_t evd_camera_trans;
	static evalue_def_t *last_evalue_def() { return &evd_camera_trans; }
};

#endif
