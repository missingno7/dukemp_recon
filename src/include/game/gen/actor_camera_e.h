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
	camera_shot_t &operator=(const camera_shot_t &a) { memcpy(this, &a, sizeof(*this)); return *this; }	// existence inferred: 0x8c920
	void clear() { memset(this, 0, sizeof(*this)); field_28 = true; }	// existence and name inferred: 0x8c2f0
};

class actor_camera_e : public class_137000 {	// size 0xb94
public:
	camera_shot_t field_a64;	// 0xa64
	camera_shot_t field_ac4;	// 0xac4
	float field_b24;	// 0xb24
	int field_b28;	// 0xb28
	bool field_b2c;	// 0xb2c
	unsigned int field_b30;	// 0xb30, frames since the start, at most 4
	class_137000 *field_b34;	// 0xb34, the object that it films
	class_137000 *field_b38;	// 0xb38, the same in the last frame
	vptrlist_t field_b3c;	// 0xb3c, of camera_shot_t
	bmem_manager field_b50;	// 0xb50
	vec3_t field_b64;	// 0xb64
	vec3_t field_b70;	// 0xb70
	vec3_t field_b7c;	// 0xb7c
	vec3_t field_b88;	// 0xb88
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
	virtual void vf_97(entity_proc_t *new_server);
	virtual void vf_107();	// slot 107
	virtual void vf_108();	// slot 108
	virtual void vf_109();	// slot 109
	virtual void vf_110();	// slot 110
	void sub_8c2f0();
	void sub_8cbb0(camera_shot_t *new_shot);
	void sub_8cc80(class_137000 *target);
	class_137000 *sub_8d590(class_137000 *target);
	void sub_8d5c0(class_137000 *target);
};

#endif
