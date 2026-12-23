// camera_quake: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CAMERA_QUAKE_E_H
#define GAME_CAMERA_QUAKE_E_H
#include "game/gen/class_1402d0.h"

extern const char *classname_camera_quake;

class camera_quake_e : public class_1402d0 {	// size 0x178
public:
	int intensity;	// 0x168
	float ramp_time;	// 0x16c
	float start_time;	// 0x170
	int level;	// 0x174, rises to intensity and falls back to 0
	camera_quake_e();
	virtual ~camera_quake_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_ramp_time; }
	virtual const char *get_classname() { return classname_camera_quake; }
	virtual const char *get_default_name() { return classname_camera_quake; }
	virtual void handler();
	virtual void vf_64();
	static evalue_def_t evd_intensity, evd_ramp_time;
	static evalue_def_t *last_evalue_def() { return &evd_ramp_time; }
};

#endif
