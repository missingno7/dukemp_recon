// Physics of the world of the server: which objects a moving box or a ray touches, and how an object moves. File name: ours.
#include "prism3d/physics.h"
#include "prism3d/material.h"
#include "prism3d/srv.h"
#include "prism3d/sys.h"
#include "p3/p3_system.h"
#include "prism3d/cmd.h"
#include <malloc.h>
#include <string.h>

static collision_history_t collide_history;
static int frame;
static cvar_t p_verbose = { "p_verbose", "", 2 };

P3_EXPORT bool phys_bound_collide(server_t *w, const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *hit, tmatcher_t *stop, tmatcher_t *coll)
{
	bool rc = false;

	if (w && w->physics) {
		vdatalist_t links, contacts;
		w->physics->begin(0, stop, coll, &links, &contacts, &collide_history);
		w->physics->link_bound(from, to, size);
		w->physics->trace_bound(from, to, size, hit);
		rc = collide_history.list.get_count() != 0;
		w->physics->unlink_bound();
		w->physics->end();
	}
	return rc;
}

P3_EXPORT bool phys_ray_collide(server_t *w, const vec3_t &from, const vec3_t &to, vec3_t *hit, tmatcher_t *stop, tmatcher_t *coll)
{
	bool rc = false;

	if (w && w->physics) {
		vdatalist_t links, contacts;
		w->physics->begin(0, stop, coll, &links, &contacts, &collide_history);
		w->physics->link_ray(from, to);
		w->physics->trace_ray(from, to, hit);
		rc = collide_history.list.get_count() != 0;
		w->physics->unlink_ray();
		w->physics->end();
	}
	return rc;
}

P3_EXPORT colldesc_t *phys_bound_test(server_t *w, const vec3_t &from, const vec3_t &to, const vec3_t &size, tmatcher_t *stop, tmatcher_t *coll)
{
	colldesc_t *rc = 0;

	if (w && w->physics) {
		vdatalist_t links, contacts;
		vec3_t hit;
		w->physics->begin(0, stop, coll, &links, &contacts, &collide_history);
		w->physics->link_bound(from, to, size);
		w->physics->trace_bound(from, to, size, &hit);
		if (collide_history.list.get_count())
			rc = (colldesc_t *)vdatalist_t::get_data(collide_history.list.get_first());
		w->physics->unlink_bound();
		w->physics->end();
	}
	return rc;
}

P3_EXPORT colldesc_t *phys_ray_test(server_t *w, const vec3_t &from, const vec3_t &to, tmatcher_t *stop, tmatcher_t *coll)
{
	colldesc_t *rc = 0;

	if (w && w->physics) {
		vdatalist_t links, contacts;
		vec3_t hit;
		w->physics->begin(0, stop, coll, &links, &contacts, &collide_history);
		w->physics->link_ray(from, to);
		w->physics->trace_ray(from, to, &hit);
		if (collide_history.list.get_count())
			rc = (colldesc_t *)vdatalist_t::get_data(collide_history.list.get_first());
		w->physics->unlink_ray();
		w->physics->end();
	}
	return rc;
}

P3_EXPORT int phys_ray_visible(server_t *w, const vec3_t &from, const vec3_t &to, tmatcher_t *stop)
{
	bool blocked = false;

	if (w && w->physics) {
		w->physics->begin(0, stop, 0, 0, 0, 0);
		blocked = w->physics->ray_blocked(from, to);
		w->physics->end();
	}
	return !blocked;
}

P3_EXPORT void phys_simulate_step(server_t *w, object_e *object, const vec3_t &delta, vec3_t *result)
{
	if (w && w->physics) {
		*result = delta;
		w->physics->simulate_step(object, result, &collide_history);
		*result += object->get_world_pos();
	}
}

P3_EXPORT collision_history_t *phys_collide_history(server_t *w)
{
	return &collide_history;
}

P3_EXPORT phys_constraint_t *phys_constraint_create(server_t *w, int type, object_e *object, object_e *other)
{
	if (w && w->physics)
		return w->physics->constraint_create(type, object, other);
	return 0;
}

P3_EXPORT void phys_constraint_delete(server_t *w, phys_constraint_t *c)
{
	if (w && w->physics)
		w->physics->constraint_delete(c);
}

P3_EXPORT void phys_reassure_touch(server_t *w, object_e *object, object_e *other)
{
	if (w && w->physics)
		w->physics->reassure_touch(object, other);
}

#define PHYS_VERBOSE() (p_verbose.text[0] == 'd' || p_verbose.text[0] == 'w')
#define PHYS_WATCH(o) (p_verbose.text[0] == 'w' && !_stricmp((o)->name, &p_verbose.text[2]))

physics_t::physics_t()
{
	contact_mm.set_pars(vdatalist_t::get_node_size(sizeof(phys_contact_t)), 16);
	link_mm.set_pars(vdatalist_t::get_node_size(sizeof(phys_link_t)), 16);
	carried_mm.set_pars(vdatalist_t::get_node_size(sizeof(phys_carried_t)), 4);
	touches.init_mm(sizeof(phys_touch_t), 16, &touch_mm);
	states.init_mm(sizeof(phys_state_t), 4, &state_mm);
	constraints.init_mm(sizeof(phys_constraint_data_t), 4, &constraint_mm);
	accept_matcher.reset_rules(true);
	deny_matcher.reset_rules(false);
	material_db_request();
	vptrlist_t::init_mm_only(16, &object_mm);
	objects.init_mm(&object_mm);
	moved.init_mm(&object_mm);
	stop_matcher = 0;
	coll_matcher = 0;
	links = 0;
	contacts = 0;
	history = 0;
	current = 0;
	if (!cvar_get("p_verbose"))
		cvar_register_variable(&p_verbose, false);
	depth = 0;
	trace_cycles[1] = 0;
	link_cycles[1] = 0;
	trace_cycles[0] = 0;
	ray_cycles = 0;
	clear_cycles = 0;
	link_cycles[0] = 0;
	queries = 0;
}

physics_t::~physics_t()
{
	states.remove_all();
	touches.remove_all();
	constraints.remove_all();
	objects.remove_all();
	moved.remove_all();
	material_db_release();
}

void physics_t::insert(object_e *object)
{
	if (!(object->type & 0x40)) {
		vptrlist_t::node_t *n;
		for (n = objects.get_first(); n; n = objects.get_next(n)) {
			object_e *o = (object_e *)vptrlist_t::get_ptr(n);
			if (!o || o->mass.priority >= object->mass.priority)
				break;
		}
		objects.insert(n, object);
	}
}

void physics_t::remove(object_e *object)
{
	objects.remove_ptr_try(object);
}

void physics_t::begin(object_e *object, tmatcher_t *stop, tmatcher_t *coll, vdatalist_t *l, vdatalist_t *c, collision_history_t *h)
{
	phys_state_t *s = (phys_state_t *)vdatalist_t::get_data(states.append());
	s->stop_matcher = stop_matcher;
	s->coll_matcher = coll_matcher;
	s->links = links;
	s->contacts = contacts;
	s->history = history;
	s->object = current;
	current = object;
	stop_matcher = stop ? stop : &accept_matcher;
	coll_matcher = coll ? coll : &deny_matcher;
	links = l;
	contacts = c;
	history = h;
	if (links)
		links->init_mm(&link_mm);
	if (contacts)
		contacts->init_mm(&contact_mm);
	if (!object)
		queries++;
}

void physics_t::end()
{
	phys_state_t *s = (phys_state_t *)vdatalist_t::get_data(states.get_last());
	current = s->object;
	stop_matcher = s->stop_matcher;
	coll_matcher = s->coll_matcher;
	links = s->links;
	contacts = s->contacts;
	history = s->history;
	states.remove_last();
}

bool physics_t::clip(object_e *object, cdata_t *clist, const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *hit, vec4_t *plane, void **mat)
{
	vec3_t rfrom, rto;

	if (current && (current->type & 0x100)) {
		vec3_t rhit;
		rfrom.subm(object->get_world_pos(), from);
		rto.addm(rfrom, from);
		rto.sub(to);
		cdata_t *own = current->link_clist(rfrom, rto, object->mass.dimensions);
		bool rc = current->clip_vector(object, own, rfrom, rto, object->mass.dimensions, &rhit, plane, mat);
		rhit.sub(rfrom);
		hit->subm(from, rhit);
		return rc;
	}
	vec3_t pos = object->get_world_pos();
	rfrom.subm(from, pos);
	rto.subm(to, pos);
	bool rc = object->clip_vector(current, clist, rfrom, rto, size, hit, plane, mat);
	hit->sub(rfrom);
	hit->add(from);
	return rc;
}

bool physics_t::ray_blocked(const vec3_t &from, const vec3_t &to)
{
	unsigned __int64 start = tmr_get_cycles();
	bool rc = false;
	float length = vec3_dist(from, to);

	for (vptrlist_t::node_t *n = objects.get_first(); n; n = objects.get_next(n)) {
		object_e *object = (object_e *)vptrlist_t::get_ptr(n);
		if (!object->mass.physics)
			continue;
		if (!stop_matcher->validate(object))
			continue;
		vec3_t pos = object->get_world_pos();
		vec3_t rfrom, rto;
		rfrom.subm(from, pos);
		rto.subm(to, pos);
		if (!object->mass.bsphere.overlap_edge(rfrom, rto, &length))
			continue;
		if (object->ray_test(from, to)) {
			rc = true;
			break;
		}
	}
	ray_cycles += tmr_get_cycles() - start;
	return rc;
}

// The corner of a box in the direction of the signs.
static inline void set_corner(vec3_t *r, const vec3_t &center, const vec3_t &dim, const vec3_t &sign)
{
	(*r)[0] = center[0] + dim[0] * sign[0];
	(*r)[1] = center[1] + dim[1] * sign[1];
	(*r)[2] = center[2] + dim[2] * sign[2];
}

// Notes the planes that the movement from-to presses against. pos: where the object stopped, size: of its box, a little enlarged.
// Collects the planes that a box of the given size touches on its way, one entry for each direction: the entries of the list "contacts".
void physics_t::find_contacts(const vec3_t &from, const vec3_t &to, const vec3_t &pos, const vec3_t &size)
{
	contacts->remove_all();

	vec3_t delta, rpos, box, rfrom;
	vec3_t corners[8];

	delta.subm(to, from);
	{
		vec3_t center, dim;
		center = pos;
		dim = current->mass.dimensions;
		float offset = current ? -current->mass.dimensions_yred : 0.0f;
		if (current)
			dim[1] -= (float)fabs(current->mass.dimensions_yred);
		center[1] += offset;
		set_corner(&corners[0], center, dim, vec3_t(-1.0f, -1.0f, 1.0f));
		set_corner(&corners[1], center, dim, vec3_t(1.0f, -1.0f, 1.0f));
		set_corner(&corners[2], center, dim, vec3_t(1.0f, -1.0f, -1.0f));
		set_corner(&corners[3], center, dim, vec3_t(-1.0f, -1.0f, -1.0f));
		set_corner(&corners[4], center, dim, vec3_t(-1.0f, 1.0f, 1.0f));
		set_corner(&corners[5], center, dim, vec3_t(1.0f, 1.0f, 1.0f));
		set_corner(&corners[6], center, dim, vec3_t(1.0f, 1.0f, -1.0f));
		set_corner(&corners[7], center, dim, vec3_t(-1.0f, 1.0f, -1.0f));
	}
	for (vdatalist_t::node_t *n = links->get_first(); n; n = links->get_next(n)) {
		phys_link_t *l = (phys_link_t *)vdatalist_t::get_data(n);
		object_e *object = l->object;
		if (!l->hit || !l->stop)
			continue;
		rpos.subm(pos, object->get_world_pos());
		cdata_t *clist = l->clist;
		box.addm(size, vec3_t(5.0f, 5.0f, 5.0f));
		for (; clist; clist = clist->next) {
			if (!object->clip_point(current, clist, rpos, box))
				continue;
			vec4_t planes[64];
			int count;
			rfrom.subm(from, object->get_world_pos());
			if (object->type & 0x100)
				count = object->refl_planes(current, clist, rpos, delta, box, planes, 64);
			else
				count = object->refl_planes(current, clist, rfrom, delta, size, planes, 64);
			if (count == 0)
				continue;
			if (count < 0) {
				message("reflection buffer overflow");
				continue;
			}
			while (count--) {
				int inside = 0;
				vec4_t plane;
				translate_plane(&plane, planes[count], object->get_world_pos());
				if (object->type & 0x100) {
					for (int i = 0; i < 8; i++)
						inside += point_right(corners[i], plane) ? 1 : 0;
				} else {
					inside = 8;
				}
				if (inside <= 0)
					continue;
				material_t *m = material_get_data(clist->material_idx);
				phys_contact_t *c;
				vdatalist_t::node_t *q;
				bool known = false;
				for (q = contacts->get_first(); q; q = contacts->get_next(q)) {
					c = (phys_contact_t *)vdatalist_t::get_data(q);
					if (vec3_dist_squared(plane, c->plane) <= 0.001f * 0.001f) {
						known = true;
						break;
					}
				}
				if (known) {
					c->steep |= current->mass.walkable_epsi > vec3_dot(current->mass.walkable_norm, c->plane);
					c->edge |= inside != 8;
					c->friction = V_MAX(c->friction, m ? m->unk_0 : 1.0f);
					c->object = c->object->mass.priority >= object->mass.priority ? c->object : object;
					if (m && c->priority < m->unk_4 && c->object->mass.priority <= object->mass.priority) {
						c->material_idx = clist->material_idx;
						c->priority = m->unk_4;
						c->plane = plane;
						c->object = object;
					}
				} else {
					c = (phys_contact_t *)vdatalist_t::get_data(contacts->append());
					c->plane = plane;
					c->edge = inside != 8;
					c->friction = m ? m->unk_0 : 1.0f;
					c->object = object;
					c->used = false;
					c->material_idx = clist->material_idx;
					c->priority = m ? m->unk_4 : -1;
					c->steep = current->mass.walkable_epsi > vec3_dot(c->plane, current->mass.walkable_norm);
				}
			}
		}
	}
}

bool physics_t::clear_bound(const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *hit, vec4_t *plane)
{
	bool rc = true;
	bool done = false;
	float best = 0.0f;
	unsigned __int64 start = tmr_get_cycles();
	vec4_t normal;

	normal.set(0.0f, 1.0f, 0.0f, 0.0f);

	for (vdatalist_t::node_t *n = links->get_first(); !done && n; n = links->get_next(n)) {
		phys_link_t *l = (phys_link_t *)vdatalist_t::get_data(n);
		object_e *object = l->object;
		if (l->stop) {
			for (cdata_t *clist = l->clist; clist; clist = clist->next) {
				vec3_t pos;
				if (clip(object, clist, from, to, size, &pos, &normal, 0)) {
					if (hit) {
						float d = vec3_dist_squared(pos, from);
						if (rc) {
							rc = false;
							best = d;
							*hit = pos;
							if (plane)
								*plane = normal;
						} else if (d < best) {
							best = d;
							*hit = pos;
							if (plane)
								*plane = normal;
						}
					} else {
						rc = false;
						done = true;
						break;
					}
				}
			}
		}
	}
	clear_cycles += tmr_get_cycles() - start;
	return rc;
}

// Moves the objects that hang on this one. When one of them is stopped, delta gets shorter.
void physics_t::move_carried(object_e *object, vec3_t *delta)
{
	vdatalist_t carried;
	vdatalist_t::node_t *n;

	if (delta->length_squared() < 0.001f * 0.001f)
		return;
	vec3_t dir;
	dir = *delta;
	dir.normalize();
	carried.init_mm(&carried_mm);
	for (n = constraints.get_first(); n; n = constraints.get_next(n)) {
		phys_constraint_data_t *c = (phys_constraint_data_t *)vdatalist_t::get_data(n);
		if (c->type == 1 && c->object == object) {
			phys_carried_t *m = (phys_carried_t *)vdatalist_t::get_data(carried.append());
			m->object = c->other;
			simulate(m->object, false, false, 0, 0);
			m->object->set_delta_external(*delta, object);
			vec3_t pos = m->object->get_world_pos();
			simulate(m->object, true, false, 0, 0);
			m->moved.subm(m->object->get_world_pos(), pos);
			if (m->moved.length_squared() < delta->length_squared() * 0.999f) {
				delta->mulm(dir, m->moved.length());
			}
		}
	}
	float limit = delta->length_squared() * 1.001f;
	for (n = carried.get_first(); n; n = carried.get_next(n)) {
		phys_carried_t *m = (phys_carried_t *)vdatalist_t::get_data(n);
		if (m->moved.length_squared() > limit) {
			m->moved.sub(*delta);
			m->object->set_delta_external(m->moved, object);
			simulate(m->object, false, false, 0, 0);
		}
	}
	carried.remove_all();
}

void physics_t::process(double tdelta)
{
	unsigned __int64 start = tmr_get_cycles();
	int count = 0;

	frame++;
	touches.remove_all();
	moved.remove_all();
	for (vptrlist_t::node_t *n = objects.get_first(); n; n = objects.get_next(n)) {
		object_e *object = (object_e *)vptrlist_t::get_ptr(n);
		if (object && object->mass.physics) {
			if (object->mass.rotation_velocity.length_squared() > 0.0001) {
				object->mass.c_rotation += object->mass.rotation_velocity * (float)tdelta;
				object->set_transforms_dirty();
			}
			simulate(object, false, false, 0, 0);
			count++;
		}
	}
	if (!count)
		return;
	unsigned __int64 total = tmr_get_cycles() - start;
	unsigned __int64 api = link_cycles[1] + trace_cycles[1] + ray_cycles;
	if (total && (p_verbose.text[0] == 'd' || p_verbose.text[0] == 'w')) {
			message("\\b++ physics proc[%3d]         (bld:mov:ver) [%4.1f %4.1f %4.1f] ms", count,
				(float)tmr_cycles_to_usec(link_cycles[0]) * 0.001f, (float)tmr_cycles_to_usec(trace_cycles[0]) * 0.001f, (float)tmr_cycles_to_usec(clear_cycles) * 0.001f);
			message("\\b++ physics API [%3d] %4.1f ms (bld:mov:ray) [%4.1f %4.1f %4.1f] ms", queries,
				(float)tmr_cycles_to_usec(api) * 0.001f, (float)tmr_cycles_to_usec(link_cycles[1]) * 0.001f, (float)tmr_cycles_to_usec(trace_cycles[1]) * 0.001f, (float)tmr_cycles_to_usec(ray_cycles) * 0.001f);
	} else if (total && p_verbose.text[0] == 't') {
			message("\\b++ physics proc[%3d] %4.1f ms (bld:mov:ver) [%4.1f %4.1f %4.1f] ms", count,
				(float)tmr_cycles_to_usec(total) * 0.001f, (float)tmr_cycles_to_usec(link_cycles[0]) * 0.001f, (float)tmr_cycles_to_usec(trace_cycles[0]) * 0.001f, (float)tmr_cycles_to_usec(clear_cycles) * 0.001f);
			message("\\b++ physics API [%3d] %4.1f ms (bld:mov:ray) [%4.1f %4.1f %4.1f] ms", queries,
				(float)tmr_cycles_to_usec(api) * 0.001f, (float)tmr_cycles_to_usec(link_cycles[1]) * 0.001f, (float)tmr_cycles_to_usec(trace_cycles[1]) * 0.001f, (float)tmr_cycles_to_usec(ray_cycles) * 0.001f);
	}
	trace_cycles[0] = 0;
	ray_cycles = 0;
	clear_cycles = 0;
	link_cycles[0] = 0;
	trace_cycles[1] = 0;
	link_cycles[1] = 0;
	queries = 0;
}

void physics_t::simulate_step(object_e *object, vec3_t *delta, collision_history_t *h)
{
	simulate(object, false, true, delta, h);
}

void physics_t::link_bound(const vec3_t &from, const vec3_t &to, const vec3_t &size)
{
	unsigned __int64 start = tmr_get_cycles();
	float radius;
	vec3_mag_rgh(&radius, size);
	radius += 1.0f;
	float length = vec3_dist(from, to);

	for (vptrlist_t::node_t *n = objects.get_first(); n; n = objects.get_next(n)) {
		object_e *object = (object_e *)vptrlist_t::get_ptr(n);
		if (current == object || !object->mass.physics)
			continue;
		bool stop = false;
		bool coll = false;
		if (coll_matcher->validate(object) && (!current || !object->mass.coll_imatcher.validate(current)))
			coll = true;
		if (stop_matcher->validate(object) && (!current || !object->mass.stop_imatcher.validate(current)))
			stop = true;
		if (stop || coll) {
			vec3_t box = size;
			vec3_t pos = object->get_world_pos();
			vec3_t rfrom, rto;
			rfrom.subm(from, pos);
			rto.subm(to, pos);
			if (!object->mass.bsphere.overlap_edge(rfrom, rto, radius, &length))
				continue;
			cdata_t *clist = object->link_clist(rfrom, rto, box);
			if (clist) {
				phys_link_t *l = (phys_link_t *)vdatalist_t::get_data(links->append());
				l->object = object;
				l->hit = false;
				l->clist = clist;
				l->stop = stop;
				object->lock();
			}
		}
	}
	link_cycles[current == 0] += tmr_get_cycles() - start;
}

void physics_t::unlink_bound()
{
	unsigned __int64 start = tmr_get_cycles();

	for (vdatalist_t::node_t *n = links->get_first(); n; n = links->get_first()) {
		phys_link_t *l = (phys_link_t *)vdatalist_t::get_data(n);
		l->object->unlink_clist(l->clist);
		l->object->unlock();
		links->remove_first();
	}
	link_cycles[current == 0] += tmr_get_cycles() - start;
}

void physics_t::link_ray(const vec3_t &from, const vec3_t &to)
{
	unsigned __int64 start = tmr_get_cycles();
	float length = vec3_dist(from, to);

	for (vptrlist_t::node_t *n = objects.get_first(); n; n = objects.get_next(n)) {
		object_e *object = (object_e *)vptrlist_t::get_ptr(n);
		if (current == object || !object->mass.physics)
			continue;
		bool stop = false;
		bool coll = false;
		if (coll_matcher->validate(object) && (!current || !object->mass.coll_imatcher.validate(current)))
			coll = true;
		if (stop_matcher->validate(object) && (!current || !object->mass.stop_imatcher.validate(current)))
			stop = true;
		if (!stop && !coll)
			continue;
		vec3_t pos = object->get_world_pos();
		vec3_t rfrom, rto;
		rfrom.subm(from, pos);
		rto.subm(to, pos);
		if (!object->mass.bsphere.overlap_edge(rfrom, rto, &length))
			continue;
		phys_link_t *l = (phys_link_t *)vdatalist_t::get_data(links->append());
		l->object = object;
		l->hit = false;
		l->clist = 0;
		l->stop = stop;
		object->lock();
	}
	link_cycles[current == 0] += tmr_get_cycles() - start;
}

void physics_t::unlink_ray()
{
	unsigned __int64 start = tmr_get_cycles();

	for (vdatalist_t::node_t *n = links->get_first(); n; n = links->get_first()) {
		((phys_link_t *)vdatalist_t::get_data(n))->object->unlock();
		links->remove_first();
	}
	link_cycles[current == 0] += tmr_get_cycles() - start;
}

vec3_t physics_t::find_clear(const vec3_t &from, const vec3_t &to)
{
	int tries = 5;
	bool found = false;
	vec3_t delta, pos, next;

	delta.subm(to, from);
	if (0.05f * 0.05f >= delta.length_squared())
		return to;
	delta.normalize();
	delta.mul(0.05f);
	pos = from;
	do {
		next.addm(pos, delta);
		if (found || clear_bound(to, next, current->mass.dimensions, &pos, 0))
			found = true;
	} while (vec3_dist_squared(pos, to) > 0.05f * 0.05f && tries-- && !found);
	if (!found)
		return to;
	return next;
}

phys_constraint_t *physics_t::constraint_create(int type, object_e *object, object_e *other)
{
	phys_constraint_t *c = (phys_constraint_t *)constraints.append();

	c->data.type = type;
	c->data.object = object;
	c->data.other = other;
	if (type == 1) {
		other->mass.stop_matcher.deny_ptr(object);
		object->mass.stop_matcher.deny_ptr(other);
	}
	return c;
}

void physics_t::constraint_delete(phys_constraint_t *c)
{
	if (c->data.type == 1) {
		c->data.other->mass.stop_matcher.reset_ptr(c->data.object);
		c->data.object->mass.stop_matcher.reset_ptr(c->data.other);
	}
	constraints.remove_pos(c);
}

void physics_t::reassure_touch(object_e *object, object_e *other)
{
	if (other->mass.steady || other->mass.priority <= object->mass.priority)
		return;
	bool found = false;
	for (vdatalist_t::node_t *n = touches.get_first(); !found && n; n = touches.get_next(n)) {
		phys_touch_t *t = (phys_touch_t *)vdatalist_t::get_data(n);
		if (t->other == object && t->object == other)
			found = true;
		else
			found = false;
	}
	if (!found) {
		phys_touch_t *t = (phys_touch_t *)vdatalist_t::get_data(touches.append());
		t->object = other;
		t->other = object;
	}
}

// Traces a box; false when nothing is hit. Stands at the end because find_slides (0xda40), which comes before it in the original, is not here yet:
// at its address position 6 bytes differ.
bool physics_t::trace_bound(const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *end)
{
	void *mat = 0;
	colldesc_t nearest, desc;
	vec3_t hit;
	vec4_t plane;
	float best = vec3_dist_squared(from, to) + 5.0f;
	bool rc = false;
	unsigned __int64 start = tmr_get_cycles();

	history->clear();
	vec3_t delta = to - from;
	vec3_t dir = delta;
	vec3_t box = size;
	if (!delta.length_squared())
		return false;
	vec3_normalize_fast(&dir, dir);
	for (vdatalist_t::node_t *n = links->get_first(); n; n = links->get_next(n)) {
		phys_link_t *l = (phys_link_t *)vdatalist_t::get_data(n);
		object_e *object = l->object;
		l->hit = false;
		for (cdata_t *clist = l->clist; clist; clist = clist->next) {
			if (clip(object, clist, from, to, box, &hit, &plane, &mat)) {
				if (l->stop) {
					if (object->mass.coll_exact) {
						vec3_t pos = object->get_world_pos();
						vec3_t rfrom, rto;
						rfrom.subm(hit, pos);
						rto.subm(to, pos);
						if (!object->exact_collision(current, rfrom, rto, box, &rfrom, &plane, &mat))
							continue;
						hit.addm(rfrom, object->get_world_pos());
					}
					float d = vec3_dist_squared(hit, from);
					l->hit = true;
					if (d < best) {
						*end = hit;
						nearest.local_pos = hit;
						nearest.plane = plane;
						nearest.field_20 = dir;
						nearest.field_30 = mat;
						nearest.entity = object;
						nearest.material_idx = clist->material_idx;
						nearest.field_38 = from;
						nearest.field_44 = to;
						rc = true;
						best = d;
					}
				} else {
					if (object->mass.coll_exact) {
						vec3_t pos = object->get_world_pos();
						vec3_t rfrom, rto;
						rfrom.subm(hit, pos);
						rto.subm(to, pos);
						if (!object->exact_collision(current, rfrom, rto, box, &rfrom, &plane, &mat))
							continue;
						hit.addm(rfrom, object->get_world_pos());
					}
					desc.local_pos = hit;
					desc.plane = plane;
					desc.field_20 = dir;
					desc.field_20.normalize();
					desc.entity = object;
					desc.field_30 = mat;
					desc.time = vec3_dist(hit, from);
					desc.material_idx = clist->material_idx;
					desc.field_38 = from;
					desc.field_44 = to;
					history->add(&desc, false);
				}
			}
		}
	}
	if (rc) {
		nearest.time = sqrt_rgh(best);
		vec3_normalize(&nearest.field_20);
		history->add(&nearest, true);
	}
	trace_cycles[current == 0] += tmr_get_cycles() - start;
	return rc;
}

bool physics_t::trace_ray(const vec3_t &from, const vec3_t &to, vec3_t *end)
{
	void *mat = 0;
	colldesc_t nearest, desc;
	vec3_t hit;
	vec4_t plane;
	int material_idx;
	float best = vec3_dist_squared(from, to) + 5.0f;
	bool rc = false;
	unsigned __int64 start = tmr_get_cycles();

	history->clear();
	vec3_t delta = to - from;
	vec3_t dir = delta;
	if (!delta.length_squared())
		return false;
	vec3_normalize_fast(&dir, dir);
	for (vdatalist_t::node_t *n = links->get_first(); n; n = links->get_next(n)) {
		phys_link_t *l = (phys_link_t *)vdatalist_t::get_data(n);
		object_e *object = l->object;
		if (object->ray_collide(from, to, &hit, &plane, &mat, &material_idx)) {
			if (l->stop) {
				float d = vec3_dist_squared(hit, from);
				l->hit = true;
				if (d < best) {
					*end = hit;
					nearest.local_pos = hit;
					nearest.plane = plane;
					nearest.field_20 = dir;
					nearest.field_30 = mat;
					nearest.entity = object;
					nearest.material_idx = material_idx;
					nearest.field_38 = from;
					nearest.field_44 = to;
					rc = true;
					best = d;
				}
			} else {
				desc.local_pos = hit;
				desc.plane = plane;
				desc.field_20 = dir;
				desc.field_20.normalize();
				desc.entity = object;
				desc.field_30 = mat;
				desc.time = vec3_dist(hit, from);
				desc.material_idx = material_idx;
				desc.field_38 = from;
				desc.field_44 = to;
				history->add(&desc, false);
			}
		}
	}
	if (rc) {
		nearest.time = sqrt_rgh(best);
		vec3_normalize(&nearest.field_20);
		history->add(&nearest, true);
	}
	ray_cycles += tmr_get_cycles() - start;
	return rc;
}
