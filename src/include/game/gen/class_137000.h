// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_137000_H
#define GAME_CLASS_137000_H
#include "game/game.h"

class monst_hovermech3_e;

class class_137000 : public object_e {	// size 0xa64
public:
	bool field_a14;	// 0xa14
	bool field_a15;	// 0xa15
	int field_a18;	// 0xa18
	int field_a1c;	// 0xa1c
	int field_a20;	// 0xa20
	int field_a24;	// 0xa24
	int field_a28;	// 0xa28
	char unk_a2c[8];
	int field_a34;	// 0xa34
	bmem_manager field_a38;	// 0xa38
	char unk_a4c[4];
	int field_a50;	// 0xa50
	int field_a54;	// 0xa54
	char unk_a58[8];
	int field_a60;	// 0xa60
	class_137000();
	virtual ~class_137000();
	virtual void c_handler();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void possessed();
	virtual void dropped();
	virtual void net_send_user_state(void *);
	virtual void net_receive_user_state(void *);
	virtual void net_recv_update(bool);
	virtual bool clip_vector(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **);
	virtual bool clip_point(object_e *, cdata_t *, const vec3_t &, const vec3_t &);
	virtual int refl_planes(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec4_t *, int);
	virtual void update_local_transforms();
	virtual void block(object_e *, object_e *);
	virtual void vf_94(int a1, int a2);	// slot 94
	virtual void vf_95();	// slot 95
	virtual void vf_96();	// slot 96
	virtual void vf_97(int a1);	// slot 97
	virtual void vf_98(const vec3_t &a1);	// slot 98
	virtual void vf_99(int a1);	// slot 99
	virtual void vf_100(int a1);	// slot 100
	virtual void vf_101(int a1, int a2, int a3);	// slot 101
	virtual void vf_102(int a1, float a2, int a3, int a4, int a5);	// slot 102; a3 is a const vec3_t &
	virtual int vf_103(int a1);	// slot 103
	virtual void vf_104(int a1);	// slot 104
	virtual void vf_105(int a1, int a2, int a3, int a4);	// slot 105
	virtual void vf_106(unsigned char a1);	// slot 106
	void sub_8b520(monst_hovermech3_e *a1);
};

#endif
