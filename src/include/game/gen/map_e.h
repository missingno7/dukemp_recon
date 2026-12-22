// map: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MAP_E_H
#define GAME_MAP_E_H
#include "game/game.h"

class map_e : public world_e {	// size 0xb04
public:
	char unk_a7c[80];
	int field_acc;	// 0xacc
	int field_ad0;	// 0xad0
	int field_ad4;	// 0xad4
	int field_ad8;	// 0xad8
	int field_adc;	// 0xadc
	char unk_ae0[36];
	map_e();
	virtual ~map_e();
	virtual const char *get_classname() { return "map"; }
	virtual void handler();
	virtual void pre_init();
	virtual void destroy();
	virtual void client_init();
	virtual void client_destroy();
	virtual void draw(const vec3_t &);
	virtual void net_send_update();
	virtual void net_recv_update(bool);
	virtual bool ray_collide(const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **, int *);
	virtual bool ray_test(const vec3_t &, const vec3_t &);
	virtual bool clip_vector(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **);
	virtual bool clip_point(object_e *, cdata_t *, const vec3_t &, const vec3_t &);
	virtual int refl_planes(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec4_t *, int);
	virtual cdata_t *link_clist(const vec3_t &, const vec3_t &, const vec3_t &);
	virtual void unlink_clist(cdata_t *);
	virtual void vis_insert(object_e *);
	virtual void vis_remove(object_e *);
	virtual void vis_draw(const vec3_t &);
	virtual bool visible(const vec3_t &, unsigned int, const vec3_t *const );
	virtual bool visible(void *, unsigned int, const vec3_t *const );
	virtual void vf_103(int a1, int a2);	// slot 103
	virtual void vf_104(int a1);	// slot 104
	virtual void vf_105(int a1, int a2, int a3);	// slot 105
	virtual void vf_106(int a1);	// slot 106
	virtual void vf_107(int a1, int a2, int a3, int a4, int a5, int a6, int a7);	// slot 107
	void sub_f0880(int a1, int a2);
};

#endif
