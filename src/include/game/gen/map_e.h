// map: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MAP_E_H
#define GAME_MAP_E_H
#include "game/map_resources.h"

class map_e : public world_e {	// size 0xb04
public:
	int box_index;	// 0xa7c: next mesh of the first box of the list
	box_node_t *boxes;	// 0xa80: boxes that the search found
	vec3_t ray_start;	// 0xa84
	vec3_t ray_end;	// 0xa90
	vec3_t ray_dir;	// 0xa9c: ray_end - ray_start
	vec3_t search_min;	// 0xaa8
	vec3_t search_max;	// 0xab4
	float ray_scale[3];	// 0xac0: 1 / ray_dir, 0 where it is nearly 0
	unsigned int stamp;	// 0xacc: number of the frame
	rpacket_t **packets;	// 0xad0: one for every mesh
	cdata_t *cdata;	// 0xad4: always without planes
	int unk_ad8;	// 0xad8
	int unk_adc;	// 0xadc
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
	virtual void vf_103(mesh_t *mesh, rpacket_t *packet);	// slot 103: a packet was made
	virtual void vf_104(sector_node_t *node);	// slot 104: draws a sector
	virtual void vf_105(unsigned int index, mesh_t *mesh, c_item_t *shader_item);	// slot 105: draws a mesh
	virtual void vf_106(const vec3_t &pos);	// slot 106: draws the geometry
	virtual bool vf_107(object_e *object, const vec3_t &start, const vec3_t &end, const vec3_t &size, vec3_t *pos, vec4_t *plane, unsigned short *material);	// slot 107: moves a box
	void get_triangle(unsigned int id, const vec3_t **a, const vec3_t **b, const vec3_t **c, int *material);	// 0xeffc0
	bool find_boxes(const vec3_t &start, const vec3_t &end);	// 0xf0040
	bool next_triangle(vec3_t *a, vec3_t *b, vec3_t *c, int *material);	// 0xf01c0
	bool find_boxes(box_node_t *node);	// 0xf0440
	bool ray_hits_side(const box_node_t *node, int axis, int u, int v);	// 0xf0510
	bool ray_hits_box(const box_node_t *node);	// 0xf0680
	bool find_ray_boxes(box_node_t *node);	// 0xf0810
	bool find_ray_boxes(const vec3_t &start, const vec3_t &end);	// 0xf0880
	bool next_ray_triangle(vec3_t *a, vec3_t *b, vec3_t *c, float *t, int *material);	// 0xf0a70
};

#endif
