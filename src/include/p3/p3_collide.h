#ifndef P3_COLLIDE_H
#define P3_COLLIDE_H
#include "p3_types.h"
#include "p3_math.h"
#include "p3_containers.h"

#define KDOP_MAX 3.37e38f  // name ours

static __inline float kdop_min(float a, float b) { return a < b ? a : b; }  // names ours
static __inline float kdop_max(float a, float b) { return a > b ? a : b; }

// Statements on a volume. They were macros: with a member as first argument, the pointer is read again for every line.
// KDOP_RESET counts with the `int i' of the function that uses it.
#define KDOP_RESET(k) \
	do { \
		for (i = 0; i < 5; i++) { \
			(k).min[i] = KDOP_MAX; \
			(k).max[i] = -KDOP_MAX; \
		} \
	} while (0)
#define KDOP_ADD_POINT(k, v) \
	do { \
		const vec3_t &p = (v); \
		(k).min[0] = kdop_min((k).min[0], p[0]); \
		(k).max[0] = kdop_max((k).max[0], p[0]); \
		(k).min[1] = kdop_min((k).min[1], p[1]); \
		(k).max[1] = kdop_max((k).max[1], p[1]); \
		(k).min[2] = kdop_min((k).min[2], p[2]); \
		(k).max[2] = kdop_max((k).max[2], p[2]); \
		float d = (p[0] + p[2]) * 0.5f; \
		(k).min[3] = kdop_min((k).min[3], d); \
		(k).max[3] = kdop_max((k).max[3], d); \
		d = (p[0] - p[2]) * 0.5f; \
		(k).min[4] = kdop_min((k).min[4], d); \
		(k).max[4] = kdop_max((k).max[4], d); \
	} while (0)
#define KDOP_SET_BOX(k, lo, hi) \
	do { \
		(k).min[0] = (lo)[0]; \
		(k).max[0] = (hi)[0]; \
		(k).min[1] = (lo)[1]; \
		(k).max[1] = (hi)[1]; \
		(k).min[2] = (lo)[2]; \
		(k).max[2] = (hi)[2]; \
		(lo)[0] *= 0.5f; \
		(lo)[2] *= 0.5f; \
		(hi)[0] *= 0.5f; \
		(hi)[2] *= 0.5f; \
		(k).min[3] = (lo)[0] + (lo)[2]; \
		(k).max[3] = (hi)[0] + (hi)[2]; \
		(k).min[4] = (lo)[0] - (hi)[2]; \
		(k).max[4] = (hi)[0] - (lo)[2]; \
	} while (0)
// Bounding volume of ten planes: the three axes and the two diagonals of the xz plane. The class name is original, all members are ours.
class kdop_node_t {  // size 0x30
public:
	kdop_node_t *left;   // 0x0  null: leaf
	kdop_node_t *right;  // 0x4
	float min[5];        // 0x8
	float max[5];        // 0x1c

	void unite()
	{
		for (int i = 0; i < 5; i++) {
			min[i] = kdop_min(left->min[i], right->min[i]);
			max[i] = kdop_max(left->max[i], right->max[i]);
		}
	}
	__forceinline bool separated(const kdop_node_t &k) const
	{
		return min[0] > k.max[0] || max[0] < k.min[0] || min[1] > k.max[1] || max[1] < k.min[1] || min[2] > k.max[2] || max[2] < k.min[2]
			|| min[3] > k.max[3] || max[3] < k.min[3] || min[4] > k.max[4] || max[4] < k.min[4];
	}
	__forceinline bool excludes(const kdop_node_t &k) const
	{
		return !(k.min[0] >= min[0] && k.min[0] <= max[0] && k.max[0] >= min[0] && k.max[0] <= max[0]
			&& k.min[1] >= min[1] && k.min[1] <= max[1] && k.max[1] >= min[1] && k.max[1] <= max[1]
			&& k.min[2] >= min[2] && k.min[2] <= max[2] && k.max[2] >= min[2] && k.max[2] <= max[2]
			&& k.min[3] >= min[3] && k.min[3] <= max[3] && k.max[3] >= min[3] && k.max[3] <= max[3]
			&& k.min[4] >= min[4] && k.min[4] <= max[4] && k.max[4] >= min[4] && k.max[4] <= max[4]);
	}
	__forceinline bool excludes(const vec3_t &p) const
	{
		return p[0] < min[0] || p[0] > max[0] || p[1] < min[1] || p[1] > max[1] || p[2] < min[2] || p[2] > max[2]
			|| (p[0] + p[2]) * 0.5f < min[3] || (p[0] + p[2]) * 0.5f > max[3]
			|| (p[0] - p[2]) * 0.5f < min[4] || (p[0] - p[2]) * 0.5f > max[4];
	}
	__forceinline bool contains(const vec3_t &p) const
	{
		return p[0] >= min[0] && p[0] <= max[0] && p[1] >= min[1] && p[1] <= max[1] && p[2] >= min[2] && p[2] <= max[2]
			&& (p[0] + p[2]) * 0.5f >= min[3] && (p[0] + p[2]) * 0.5f <= max[3]
			&& (p[0] - p[2]) * 0.5f >= min[4] && (p[0] - p[2]) * 0.5f <= max[4];
	}
};

struct kdop_list_t {  // name and field names ours
	class kdop_leaf_t *next;  // 0x0  next leaf that a query found
	unsigned int count;       // 0x4
	unsigned int index[1];    // 0x8  triangles; in the tree of a cd_multi_t the top six bits select the object
};

class kdop_leaf_t : public kdop_node_t {  // name ours
public:
	kdop_list_t list;  // 0x30
};

// Triangle of a collision object. The class name is original, all members are ours.
class cd_trinfo_t {  // size 0x2c
public:
	enum { POINTS = 1, PLANE = 2, MATERIAL = 4 };
	unsigned int request;    // 0x0  what get_trinfo() has to fill in
	const vec3_t *point[3];  // 0x4
	vec4_t plane;            // 0x10
	int material;            // 0x20
	int index;               // 0x24
	bool quad;               // 0x28  first half of a quadrangle whose other half has the next index
};

class cd_object_t {  // layout: member code; field names ours
public:
    P3_API cd_object_t() { parent = NULL; }
    P3_API virtual ~cd_object_t() {}  // vslot 0
    virtual kdop_node_t *get_tree() = 0;  // vslot 1; pure (_purecall), declaration from its overrides
    virtual void get_trinfo(int, cd_trinfo_t *, bool) = 0;  // vslot 2; pure (_purecall), declaration from its overrides
    virtual void rotate_tree(const quat_t &) = 0;  // vslot 3; pure (_purecall), declaration from its overrides
    P3_API virtual void recomp_tree(kdop_node_t *);  // vslot 4
    virtual int check_plane(const vec4_t &) = 0;  // vslot 5; pure (_purecall), declaration from its overrides
    P3_API virtual bool query_box(const vec3_t &, const vec3_t &, kdop_node_t *);  // vslot 6
    P3_API virtual bool box_report(cd_trinfo_t *info, int *index);  // vslot 7
    P3_API virtual bool query_kdop(const kdop_node_t &, kdop_node_t *);  // vslot 8
    P3_API virtual bool kdop_report(cd_trinfo_t *, int *);  // vslot 9
    P3_API virtual bool query_ray(const vec3_t &, const vec3_t &, kdop_node_t *);  // vslot 10
    P3_API virtual bool ray_report(cd_trinfo_t *, float *, int *);  // vslot 11
    P3_API virtual bool query_all(kdop_node_t *);  // vslot 12
    P3_API virtual bool all_report(cd_trinfo_t *, int *);  // vslot 13
	cd_object_t *parent;  // 0x4  cd_multi_t that holds this object
private:
	char unk_8[0x1c];     // 0x8
	kdop_leaf_t *hits;    // 0x24
	int hit_index;        // 0x28
	kdop_node_t query;    // 0x2c
	vec3_t ray_delta;     // 0x5c
	vec3_t ray_inverse;   // 0x68
	vec3_t ray_from;      // 0x74
	vec3_t ray_to;        // 0x80
	bool next_leaf();
	bool find_all(kdop_node_t *node);
	bool find_kdop(kdop_node_t *node);
	bool ray_hits_side(const kdop_node_t *node, int axis, int u, int v);
	bool ray_hits(const kdop_node_t *node);
	bool find_ray(kdop_node_t *node);
	bool ray_triangle(const vec3_t &a, const vec3_t &b, const vec3_t &c, float *t);
};

// Defined behind the class: in cd_data.cpp the deleting destructor (0x3440) stands in front of it (0x3460).
inline bool cd_object_t::box_report(cd_trinfo_t *info, int *index) { return kdop_report(info, index); }

class cd_8hedr_t : public cd_object_t {  // layout: member code; field names ours; base: inlined_vtable_store
public:
    P3_API virtual void set_shape(const vec3_t &, const vec3_t &, int, quat_t *);  // vslot 14
    P3_API cd_8hedr_t(const vec3_t &, const vec3_t &, int, quat_t *);
    P3_API cd_8hedr_t();
    P3_API virtual ~cd_8hedr_t();
    P3_API virtual int check_plane(const vec4_t &);
    P3_API virtual kdop_node_t *get_tree();
    P3_API virtual void get_trinfo(int, cd_trinfo_t *, bool);
    P3_API virtual void rotate_tree(const quat_t &);
private:
	kdop_leaf_t *tree;  // 0x8c
	vec3_t lo;          // 0x90
	vec3_t hi;          // 0x9c
	int material;       // 0xa8
	vec3_t points[6];   // 0xac
	vec4_t planes[8];   // 0xf4
};

class cd_box_t : public cd_object_t {  // layout: member code; field names ours; base: inlined_vtable_store
public:
    P3_API virtual void set_shape(const vec3_t &, const vec3_t &, int, quat_t *);  // vslot 14
    P3_API cd_box_t(const vec3_t &, const vec3_t &, int, quat_t *);
    P3_API cd_box_t();
    P3_API virtual ~cd_box_t();
    P3_API virtual int check_plane(const vec4_t &);
    P3_API virtual kdop_node_t *get_tree();
    P3_API virtual void get_trinfo(int, cd_trinfo_t *, bool);
    P3_API virtual void rotate_tree(const quat_t &);
private:
	kdop_leaf_t *tree;  // 0x8c
	vec3_t lo;          // 0x90
	vec3_t hi;          // 0x9c
	int material;       // 0xa8
	vec3_t points[8];   // 0xac
	vec4_t planes[6];   // 0x10c
};

struct cd_mesh_entry_t {  // one mesh of a cd_mesh_t; name and field names ours; size 0x14
	vec3_t *points;           // 0x0  rotated copy, or the same as source
	vec3_t *source;           // 0x4
	unsigned int count;       // 0x8
	unsigned long *indices;   // 0xc
	unsigned int num_indices; // 0x10
};

class cd_mesh_t : public cd_object_t {  // layout: member code; field names ours; base: inlined_vtable_store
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
private:
	kdop_node_t *tree;          // 0x8c
	cd_mesh_entry_t *meshes;    // 0x90
	unsigned int mesh_count;    // 0x94
	unsigned int mesh_limit;    // 0x98
	unsigned int mesh_grow;     // 0x9c
	float min_size;             // 0xa0  smaller volumes are not divided
	int max_triangles;          // 0xa4  for a leaf
	bool built;                 // 0xa8
	bool copy_points;           // 0xa9
	struct cd_split_t *split(vdatalist_t *nodes, vdatalist_t *items, vdatalist_t::node_t *first, vdatalist_t::node_t *last,
		int count, const vec3_t &lo, const vec3_t &hi, int depth, bool leaf);
	int measure(const struct cd_split_t *s, int *nodes);
	kdop_node_t *make_tree(vdatalist_t *items, const struct cd_split_t *s, char **memory, char *end, int depth,
		int *min_depth, int *max_depth, int *total_depth, int *leaves);
};

class cd_multi_t : public cd_object_t {  // layout: member code; field names ours; base: inlined_vtable_store
public:
    P3_API virtual void build_begin();  // vslot 14
    P3_API virtual void build_end();  // vslot 15
    P3_API virtual bool build_object(cd_object_t *);  // vslot 16
    P3_API cd_multi_t(unsigned int = 8);  // default arguments: `default constructor closure'
    P3_API virtual ~cd_multi_t();
    P3_API virtual int check_plane(const vec4_t &);
    P3_API virtual kdop_node_t *get_tree();
    P3_API virtual void get_trinfo(int, cd_trinfo_t *, bool);
    P3_API virtual void rotate_tree(const quat_t &);
private:
	kdop_node_t *tree;           // 0x8c
	cd_object_t **objects;       // 0x90
	unsigned int object_limit;   // 0x94
	unsigned int object_count;   // 0x98
	void free_tree();
	struct cd_split_t *split(vdatalist_t *nodes, vdatalist_t *items, vdatalist_t::node_t *first, vdatalist_t::node_t *last,
		int count, const vec3_t &lo, const vec3_t &hi, int depth);
	int measure(const struct cd_split_t *s, int *nodes);
	kdop_node_t *make_tree(vdatalist_t *items, const struct cd_split_t *s, char **memory, char *end);
public:
	void mark_tree(kdop_node_t *node, unsigned int object);  // name ours
private:
	void unite_tree(kdop_node_t *node);
};

class colldesc_t {  // size 0x5c; layout from the constructor (p3shared 0x91f0), collision_history_t::add and the readers in duke_base, names ours
public:
    entity_t *entity;  // 0x0, the other side
    vec4_t plane;  // 0x4
    vec3_t local_pos;  // 0x14, relative to the object that is told
    vec3_t field_20;  // 0x20
    unsigned short material_idx;  // 0x2c, index for material_get_data
    void *field_30;  // 0x30, what clip_vector and ray_collide return
    bool field_34;  // 0x34
    vec3_t field_38;  // 0x38
    vec3_t field_44;  // 0x44
    float field_50;  // 0x50, speed of the object that moves (prism3d 0x10990)
    bool field_54;  // 0x54, cleared by collision_history_t::add
    float time;  // 0x58, the history is sorted by it
    P3_API colldesc_t();
};

class collision_history_t {  // layout from the constructor (p3shared 0x90a0); names ours
public:
    vdatalist_t list;  // 0x0
    bmem_manager mem;  // 0x10
    P3_API collision_history_t();
    P3_API ~collision_history_t();
    P3_API void add(colldesc_t *, bool);
    P3_API void clear();
    P3_API const vdatalist_t *get_list() { return &list; }  // inline: folded with the empty constructor of vec3_t
};

class vis_t {  // layout unknown
public:
    P3_API void insert(object_e *);
    P3_API void remove(object_e *);
    P3_API vis_t *sector(const vec3_t &);
};

class visbsp_entry_t {  // layout: member code; field names ours. left, right and sectors are offsets from the entry.
public:
    char unk_0[0x10];
    long left;  // 0x10
    long right;  // 0x14
    char unk_18[0x14];
    unsigned long sector_count;  // 0x2c
    long unk_30;
    long sectors[1];  // 0x34, sector_count entries; the list of meshes follows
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
