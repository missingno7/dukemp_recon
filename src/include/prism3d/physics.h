#ifndef PRISM3D_PHYSICS_H
#define PRISM3D_PHYSICS_H
// Collision queries and movement of the objects of a world. Names of the types and their members are ours; names with phys_: export table.
#include "prism3d/prism3d.h"
#include "p3/p3_containers.h"
#include "p3/p3_entity.h"
#include "p3/p3_collide.h"

class server_t;

// Bodies of inline members of classes of p3shared; inferred. They stand here and not in the shared headers because there they change the choice of
// stack slots in units that do not use them (duke_base 0x6a6e0).
inline void entity_base_t::lock(void) { refs++; }
inline void entity_base_t::unlock(void) { refs--; }

// The edge a-b, and with r a capsule around it. length: of the edge, null: not known. Bodies inferred (prism3d 0x12480, 0x127c0);
// the part for null is what the inline budget of the callers requires (0xf580).
inline bool bsphere_t::overlap_edge(const vec3_t &a, const vec3_t &b, float r, float *length)
{
	if (get_edge_squaredist(a, b, center) > (radius * 2.0f + r) * r + radsqr)
		return false;
	float reach = (length ? *length : vec3_dist(a, b)) + radius + r;
	reach *= reach;
	if (vec3_dist_squared(center, a) > reach)
		return false;
	if (vec3_dist_squared(center, b) > reach)
		return false;
	return true;
}

inline bool bsphere_t::overlap_edge(const vec3_t &a, const vec3_t &b, float *length)
{
	if (get_edge_squaredist(a, b, center) > radsqr)
		return false;
	float reach = (length ? *length : vec3_dist(a, b)) + radius;
	reach *= reach;
	if (vec3_dist_squared(center, a) > reach)
		return false;
	if (vec3_dist_squared(center, b) > reach)
		return false;
	return true;
}

struct phys_link_t {  // object that the current query may touch; size 0x10
	object_e *object;    // 0x0
	bool hit;            // 0x4
	cdata_t *clist;      // 0x8  from object_e::link_clist
	bool stop;           // 0xc  false: it is only reported
};

struct phys_contact_t {  // plane that limits a movement; size 0x2c
	object_e *object;    // 0x0
	vec4_t plane;        // 0x4
	bool edge;           // 0x14  not all corners of the box are behind the plane
	float friction;      // 0x18
	bool used;           // 0x1c
	int material_idx;    // 0x20
	int priority;        // 0x24  of the material
	bool steep;          // 0x28
};

struct phys_touch_t {  // size 0x8
	object_e *object;    // 0x0
	object_e *other;     // 0x4
};

struct phys_state_t {  // query that a nested one interrupts; size 0x18
	tmatcher_t *stop_matcher;
	tmatcher_t *coll_matcher;
	vdatalist_t *links;
	vdatalist_t *contacts;
	collision_history_t *history;
	object_e *object;
};

struct phys_constraint_data_t {  // size 0xc
	int type;            // 0x0  1: the second object is carried along
	object_e *object;    // 0x4
	object_e *other;     // 0x8
};

struct phys_constraint_t : public vdatalist_t::node_t {
	phys_constraint_data_t data;
};

struct phys_carried_t {  // object that hangs on the one that moves; size 0x10
	object_e *object;    // 0x0
	vec3_t moved;        // 0x4
};

class physics_t {  // size 0x180
public:
	physics_t();
	~physics_t();
	void insert(object_e *object);
	void remove(object_e *object);
	void begin(object_e *object, tmatcher_t *stop, tmatcher_t *coll, vdatalist_t *links, vdatalist_t *contacts, collision_history_t *history);
	void end();
	bool clip(object_e *object, cdata_t *clist, const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *hit, vec4_t *plane, void **mat);
	bool trace_bound(const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *hit);
	bool trace_ray(const vec3_t &from, const vec3_t &to, vec3_t *hit);
	bool ray_blocked(const vec3_t &from, const vec3_t &to);
	void find_contacts(const vec3_t &from, const vec3_t &to, const vec3_t &pos, const vec3_t &size);
	bool clear_bound(const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *hit, vec4_t *plane);
	void move_carried(object_e *object, vec3_t *delta);
	void simulate(object_e *object, bool pushed, bool step, vec3_t *delta, collision_history_t *history);
	void process(double tdelta);
	void simulate_step(object_e *object, vec3_t *delta, collision_history_t *history);
	void link_bound(const vec3_t &from, const vec3_t &to, const vec3_t &size);
	void unlink_bound();
	void link_ray(const vec3_t &from, const vec3_t &to);
	void unlink_ray();
	vec3_t find_clear(const vec3_t &from, const vec3_t &to);
	phys_constraint_t *constraint_create(int type, object_e *object, object_e *other);
	void constraint_delete(phys_constraint_t *c);
	void reassure_touch(object_e *object, object_e *other);

	tmatcher_t accept_matcher;       // 0x0
	tmatcher_t deny_matcher;         // 0x24
	tmatcher_t *stop_matcher;        // 0x48
	tmatcher_t *coll_matcher;        // 0x4c
	vdatalist_t *contacts;           // 0x50  phys_contact_t
	vdatalist_t *links;              // 0x54  phys_link_t
	collision_history_t *history;    // 0x58
	object_e *current;               // 0x5c  object that moves; null: a query of the game
	vdatalist_t touches;             // 0x60  phys_touch_t
	vdatalist_t states;              // 0x70  phys_state_t
	vptrlist_t objects;              // 0x80  sorted by mass_t::priority
	vptrlist_t moved;                // 0x94
	vdatalist_t constraints;         // 0xa8  phys_constraint_data_t
	bmem_manager state_mm;           // 0xb8
	bmem_manager contact_mm;         // 0xcc
	bmem_manager link_mm;            // 0xe0
	bmem_manager touch_mm;           // 0xf4
	bmem_manager object_mm;          // 0x108
	bmem_manager constraint_mm;      // 0x11c
	bmem_manager carried_mm;         // 0x130
	int depth;                       // 0x144
	// Clock cycles. Index 0: for objects that move, 1: for queries of the game.
	unsigned __int64 trace_cycles[2];   // 0x148
	unsigned __int64 ray_cycles;        // 0x158
	unsigned __int64 clear_cycles;      // 0x160
	unsigned __int64 link_cycles[2];    // 0x168
	int queries;                        // 0x178
};

P3_EXPORT bool phys_bound_collide(server_t *w, const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *hit, tmatcher_t *stop, tmatcher_t *coll);
P3_EXPORT bool phys_ray_collide(server_t *w, const vec3_t &from, const vec3_t &to, vec3_t *hit, tmatcher_t *stop, tmatcher_t *coll);
P3_EXPORT colldesc_t *phys_bound_test(server_t *w, const vec3_t &from, const vec3_t &to, const vec3_t &size, tmatcher_t *stop, tmatcher_t *coll);
P3_EXPORT colldesc_t *phys_ray_test(server_t *w, const vec3_t &from, const vec3_t &to, tmatcher_t *stop, tmatcher_t *coll);
P3_EXPORT int phys_ray_visible(server_t *w, const vec3_t &from, const vec3_t &to, tmatcher_t *stop);
P3_EXPORT void phys_simulate_step(server_t *w, object_e *object, const vec3_t &delta, vec3_t *result);
P3_EXPORT collision_history_t *phys_collide_history(server_t *w);
P3_EXPORT phys_constraint_t *phys_constraint_create(server_t *w, int type, object_e *object, object_e *other);
P3_EXPORT void phys_constraint_delete(server_t *w, phys_constraint_t *c);
P3_EXPORT void phys_reassure_touch(server_t *w, object_e *object, object_e *other);

#endif
