// camera_effect_explosion: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CAMERA_EFFECT_EXPLOSION_E_H
#define GAME_CAMERA_EFFECT_EXPLOSION_E_H
#include "game/gen/class_1402d0.h"

extern const char *classname_camera_effect_explosion;

class camera_effect_explosion_e : public class_1402d0 {	// size 0x188
public:
	float field_168;	// 0x168
	int field_16c;	// 0x16c
	int field_170;	// 0x170
	float field_174;	// 0x174
	float field_178;	// 0x178
	int field_17c;	// 0x17c
	char unk_180[4];
	bool field_184;	// 0x184
	bool field_185;	// 0x185
	camera_effect_explosion_e();
	virtual ~camera_effect_explosion_e();
	virtual const char *get_classname() { return classname_camera_effect_explosion; }
	virtual const char *get_default_name() { return classname_camera_effect_explosion; }
	virtual void handler();
	virtual void vf_64();
};

#endif
