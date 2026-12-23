// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_137378_H
#define GAME_CLASS_137378_H
#include "game/gen/actor_mover_e.h"

class class_138490;

class class_137378 : public actor_mover_e {	// size 0xb7c
public:
	bool field_b1c;	// 0xb1c
	bool field_b1d;	// 0xb1d
	class_138490 *field_b20;	// 0xb20: track that the object follows
	class_138490 *field_b24;	// 0xb24: the track before
	class_138490 *field_b28;	// 0xb28: track that the camera comes from
	vec3_t field_b2c;	// 0xb2c
	vec3_t field_b38;	// 0xb38
	vec3_t field_b44;	// 0xb44, a rotation
	float field_b50;	// 0xb50
	int field_b54;	// 0xb54
	int field_b58;	// 0xb58
	int field_b5c;	// 0xb5c
	float field_b60;	// 0xb60
	float field_b64;	// 0xb64
	void *field_b68;	// 0xb68
	void *field_b6c;	// 0xb6c
	bool field_b70;	// 0xb70
	bool field_b71;	// 0xb71, in view
	float field_b74;	// 0xb74, time of the last view
	float field_b78;	// 0xb78, time of the last touch
	class_137378();
	virtual ~class_137378();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void clip_delta(vec3_t *);
	virtual void touch(colldesc_t *);
	virtual void vf_95();
	virtual void vf_96();
	virtual void vf_99(camera_shot_t *shot);
	virtual void check_ground();
	virtual void vf_131();	// slot 131
	virtual void vf_132();	// slot 132
	virtual void vf_133();	// slot 133
	virtual void vf_134(const vec3_t &position, const vec3_t &rotation);	// slot 134
	virtual void vf_135(vec3_t *dir);	// slot 135
	virtual void vf_136(vec3_t *origin);	// slot 136
	virtual int vf_137(int a1, int a2) { return a2; }	// slot 137
	virtual int vf_138(int a1) { return 0; }	// slot 138
	virtual const char *vf_139() { return "scripts/particles/decal_shadow.sc"; }	// slot 139
	virtual void vf_140();	// slot 140
	virtual void vf_141();	// slot 141
	virtual void vf_142();	// slot 142
	void sub_8d8c0();
	void sub_8e900(const vec3_t &pos, const vec3_t &dir, colldesc_t *desc);
};

#endif
