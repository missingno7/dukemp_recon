#ifndef P3_COLLIDE_H
#define P3_COLLIDE_H
#include "p3_types.h"

class kdop_node_t {  // member names ours
public:
	kdop_node_t *left;      // 0x0  null: leaf
	kdop_node_t *right;     // 0x4
	float min[5];           // 0x8
	float max[5];           // 0x1c
	int unk_30;             // 0x30
	unsigned int count;     // 0x34
	unsigned int index[1];  // 0x38  triangles of a leaf; the top six bits select the object
};

class cd_object_t {  // layout unknown
public:
    P3_API virtual ~cd_object_t();  // vslot 0
    virtual kdop_node_t *get_tree() = 0;  // vslot 1; pure (_purecall), declaration from its overrides
    virtual void get_trinfo(int, cd_trinfo_t *, bool) = 0;  // vslot 2; pure (_purecall), declaration from its overrides
    virtual void rotate_tree(const quat_t &) = 0;  // vslot 3; pure (_purecall), declaration from its overrides
    P3_API virtual void recomp_tree(kdop_node_t *);  // vslot 4
    virtual int check_plane(const vec4_t &) = 0;  // vslot 5; pure (_purecall), declaration from its overrides
    P3_API virtual bool query_box(const vec3_t &, const vec3_t &, kdop_node_t *);  // vslot 6
    P3_API virtual bool box_report(cd_trinfo_t *, int *);  // vslot 7
    P3_API virtual bool query_kdop(const kdop_node_t &, kdop_node_t *);  // vslot 8
    P3_API virtual bool kdop_report(cd_trinfo_t *, int *);  // vslot 9
    P3_API virtual bool query_ray(const vec3_t &, const vec3_t &, kdop_node_t *);  // vslot 10
    P3_API virtual bool ray_report(cd_trinfo_t *, float *, int *);  // vslot 11
    P3_API virtual bool query_all(kdop_node_t *);  // vslot 12
    P3_API virtual bool all_report(cd_trinfo_t *, int *);  // vslot 13
    P3_API cd_object_t();
};

class cd_8hedr_t : public cd_object_t {  // layout unknown; class key unknown; base: inlined_vtable_store
public:
    P3_API virtual void set_shape(const vec3_t &, const vec3_t &, int, quat_t *);  // vslot 14
    P3_API cd_8hedr_t(const vec3_t &, const vec3_t &, int, quat_t *);
    P3_API cd_8hedr_t();
    P3_API virtual ~cd_8hedr_t();
    P3_API virtual int check_plane(const vec4_t &);
    P3_API virtual kdop_node_t *get_tree();
    P3_API virtual void get_trinfo(int, cd_trinfo_t *, bool);
    P3_API virtual void rotate_tree(const quat_t &);
};

class cd_box_t : public cd_object_t {  // layout unknown; class key unknown; base: inlined_vtable_store
public:
    P3_API virtual void set_shape(const vec3_t &, const vec3_t &, int, quat_t *);  // vslot 14
    P3_API cd_box_t(const vec3_t &, const vec3_t &, int, quat_t *);
    P3_API cd_box_t();
    P3_API virtual ~cd_box_t();
    P3_API virtual int check_plane(const vec4_t &);
    P3_API virtual kdop_node_t *get_tree();
    P3_API virtual void get_trinfo(int, cd_trinfo_t *, bool);
    P3_API virtual void rotate_tree(const quat_t &);
};

class cd_mesh_t : public cd_object_t {  // layout unknown; class key unknown; base: inlined_vtable_store
public:
    P3_API virtual void build_begin(bool);  // vslot 14
    P3_API virtual void build_end();  // vslot 15
    P3_API virtual bool build_mesh(vec3_t *, unsigned int, unsigned long *, unsigned int);  // vslot 16
    P3_API cd_mesh_t(float = 10.0f, int = 4, unsigned int = 1);  // default arguments: `default constructor closure'
    P3_API virtual ~cd_mesh_t();
    P3_API virtual int check_plane(const vec4_t &);
    P3_API virtual kdop_node_t *get_tree();
    P3_API virtual void get_trinfo(int, cd_trinfo_t *, bool);
    P3_API virtual void rotate_tree(const quat_t &);
};

class cd_multi_t : public cd_object_t {  // layout unknown; class key unknown; base: inlined_vtable_store
public:
    P3_API virtual void build_begin();  // vslot 14
    P3_API virtual void build_end();  // vslot 15
    P3_API virtual bool build_object(cd_object_t *);  // vslot 16
    void mark_tree(kdop_node_t *node, unsigned int object);  // name ours
    P3_API cd_multi_t(unsigned int = 8);  // default arguments: `default constructor closure'
    P3_API virtual ~cd_multi_t();
    P3_API virtual int check_plane(const vec4_t &);
    P3_API virtual kdop_node_t *get_tree();
    P3_API virtual void get_trinfo(int, cd_trinfo_t *, bool);
    P3_API virtual void rotate_tree(const quat_t &);
};

class colldesc_t {  // layout unknown
public:
    P3_API colldesc_t();
};

class collision_history_t {  // layout unknown; class key unknown
public:
    P3_API collision_history_t();
    P3_API ~collision_history_t();
    P3_API void add(colldesc_t *, bool);
    P3_API void clear();
    P3_API const vdatalist_t *get_list();
};

class vis_t {  // layout unknown
public:
    P3_API void insert(object_e *);
    P3_API void remove(object_e *);
    P3_API vis_t *sector(const vec3_t &);
};

class visbsp_entry_t {  // layout unknown
public:
    P3_API visbsp_entry_t *get_left();
    P3_API visbsp_entry_t *get_right();
    P3_API visbsp_entry_t *get_sector(unsigned long);
    P3_API long *mesh_list();
};

P3_API bool bad_kdop_tree(cd_object_t *, kdop_node_t *);
P3_API bool cdata_clip_point(cdata_t *, const vec3_t &, const vec3_t &);
P3_API bool cdata_clip_vector(cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, vec4_t *);
P3_API void draw_kdop_tree(cd_object_t *, kdop_node_t *, int, bool);
P3_API unsigned int gdata_mesh_count(void *);
P3_API void gdata_table_read(void *, void *, void **);
P3_API int gdata_table_size(void *, void **);
#endif
