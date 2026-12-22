// actor_camera: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_CAMERA_E_H
#define GAME_ACTOR_CAMERA_E_H
#include "game/gen/class_137000.h"

extern const char *classname_actor_camera;

// Moves the camera for a while; name ours.
struct camera_shot_t {	// size 0x60
	vec3_t position;	// 0x0
	vec3_t rotation;	// 0xc
	float field_18;	// 0x18
	float field_1c;	// 0x1c
	bool field_20;	// 0x20
	bool field_21;	// 0x21
	float duration;	// 0x24
	bool field_28;	// 0x28
	vec3_t velocity;	// 0x2c
	vec3_t rotation_velocity;	// 0x38
	vec3_t impulse;	// 0x44
	vec3_t rotation_impulse;	// 0x50
	float start;	// 0x5c
};

class actor_camera_e : public class_137000 {	// size 0xb94
public:
	camera_shot_t field_a64;	// 0xa64
	camera_shot_t field_ac4;	// 0xac4
	int field_b24;	// 0xb24
	int field_b28;	// 0xb28
	bool field_b2c;	// 0xb2c
	char unk_b2d[7];
	int field_b34;	// 0xb34
	char unk_b38[4];
	vptrlist_t field_b3c;	// 0xb3c, of camera_shot_t
	bmem_manager field_b50;	// 0xb50
	char unk_b64[48];
	actor_camera_e();
	virtual ~actor_camera_e();
	virtual const char *get_classname() { return classname_actor_camera; }
	virtual const char *get_default_name() { return classname_actor_camera; }
	virtual void c_handler();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void process_input(int);
	virtual void build_camera_matrices(matrix_t *, matrix_t *);
	virtual void vf_95();
	virtual void vf_96();
	virtual void vf_97(int a1);
	virtual void vf_107();	// slot 107
	virtual void vf_108();	// slot 108
	virtual void vf_109();	// slot 109
	virtual void vf_110();	// slot 110
	void sub_8c2f0();
	void sub_8cc80(int a1);
	int sub_8d590(int a1);
	void sub_8d5c0(int a1);
};

#endif
