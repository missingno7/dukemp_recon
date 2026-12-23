// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_138490_H
#define GAME_CLASS_138490_H
#include "game/gen/class_1379c8.h"

class class_137378;
struct camera_shot_t;

class class_138490 : public class_1379c8 {	// size 0xaf8
public:
	int camera_trans;	// 0xaf4
	class_138490();
	virtual ~class_138490();
	virtual evalue_def_t *get_evalue_root() { return &evd_camera_trans; }
	virtual int vf_112() = 0;	// slot 112
	virtual void vf_113(class_137378 *object, vec3_t *move) = 0;	// slot 113
	virtual bool vf_114(class_137378 *object, vec3_t *angles) = 0;	// slot 114
	virtual int vf_115(class_137378 *object) = 0;	// slot 115
	virtual void vf_116(class_137378 *object) = 0;	// slot 116
	virtual void vf_117(vec3_t *offset, class_137378 *object) = 0;	// slot 117
	virtual void vf_118(vec3_t *offset, const vec3_t &position) = 0;	// slot 118
	virtual void vf_119(class_137378 *object, camera_shot_t *shot) = 0;	// slot 119
	virtual void vf_120(class_137378 *object, const vec3_t &position) = 0;	// slot 120
	virtual bool vf_121(class_137378 *object) = 0;	// slot 121
	virtual bool vf_122(class_137378 *object, float *a2, float *a3, bool *a4) = 0;	// slot 122
	virtual void vf_123(vec3_t *position) = 0;	// slot 123
	static evalue_def_t evd_camera_trans;
	static evalue_def_t *last_evalue_def() { return &evd_camera_trans; }
};

#endif
