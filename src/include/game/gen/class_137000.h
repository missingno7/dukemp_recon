// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_137000_H
#define GAME_CLASS_137000_H
#include "game/game.h"

struct camera_shot_t;
struct damage_source_t;
class class_12d858;
class monst_hovermech3_e;

// Text that floats above an object for a while; name ours.
struct popup_text_t {	// size 0x128
	bool local;	// 0x0: position is relative to the object
	vec3_t pos;	// 0x4
	float width;	// 0x10
	float height;	// 0x14
	ui_window_e *window;	// 0x18
	char text[256];	// 0x1c
	float alpha;	// 0x11c
	unsigned long color;	// 0x120
	float duration;	// 0x124
};

class class_137000;
struct attached_object_t {	// size 0xc, name ours
	class_137000 *object;	// 0x0
	attached_object_t *prev;	// 0x4
	attached_object_t *next;	// 0x8
};

class class_137000 : public object_e {	// size 0xa64
public:
	bool field_a14;	// 0xa14
	bool field_a15;	// 0xa15
	class_137000 *field_a18;	// 0xa18, the object this one is linked to (0x8b520)
	int field_a1c;	// 0xa1c
	attached_object_t *field_a20;	// 0xa20
	struct projectile_list_t {	// size 0x2c; no object_list_t: it has a destructor of its own (0x8b190)
		vptrlist_t list;	// 0x0
		bmem_manager mm;	// 0x14
		vptrlist_t::node_t *pos;	// 0x28, position of the running loop
	} projectiles;	// 0xa24: they know this object
	vptrlist_t popups;	// 0xa50, of popup_text_t
	class_137000();
	virtual ~class_137000();
	virtual void c_handler();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void possessed();
	virtual void dropped();
	virtual void net_send_user_state(void *file) { store_user_state(file); }
	virtual void net_receive_user_state(void *file) { restore_user_state(file); }
	virtual void net_recv_update(bool);
	virtual bool clip_vector(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **);
	virtual bool clip_point(object_e *, cdata_t *, const vec3_t &, const vec3_t &);
	virtual int refl_planes(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec4_t *, int);
	virtual void update_local_transforms();
	virtual void block(object_e *, object_e *);
	virtual vec3_t vf_94(float *radius)
	{
		*radius = mass.bsphere.radius;
		return get_world_pos();
	}	// slot 94
	virtual void vf_95();	// slot 95
	virtual void vf_96();	// slot 96
	virtual void vf_97(entity_proc_t *new_server);	// slot 97: moves it to another server
	virtual void vf_98(const vec3_t &size);	// slot 98
	virtual void vf_99(camera_shot_t *shot);	// slot 99
	virtual vec3_t vf_100();	// slot 100
	virtual void vf_101(int type, float damage, const damage_source_t *source);	// slot 101
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner) {}	// slot 102; a3 is a const vec3_t &
	virtual const char *vf_103(float *a1) { return 0; }	// slot 103
	virtual void vf_104(entity_t *entity) {}	// slot 104
	virtual void vf_105(vec3_t *out, vec3_t from);	// slot 105
	virtual void vf_106(unsigned char message) {}	// slot 106
	void sub_8ba80(class_12d858 *projectile);
	void sub_8bab0(class_12d858 *projectile);
	bool sub_8bae0(class_12d858 *projectile);	// known already
	void sub_8bb20();	// the projectiles forget this object
	void sub_8bb60(float distance);
	float sub_8bc30(vec3_t pos, object_e *object, float radius);
	popup_text_t *sub_8bfc0();
	void sub_8c030(popup_text_t *entry);
	void sub_8b520(class_137000 *entity);	// attaches it to this object
	void sub_8b580(class_137000 *entity);	// detaches it
};

#endif
