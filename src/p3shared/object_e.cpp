// Base of the entities that have a place in the world. File name ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#define P3_API __declspec(dllexport)
#include <math.h>
#include <string.h>
#include <malloc.h>
#include "p3/world_e.h"
#include "p3/startpos_e.h"
#include "p3/p3_system.h"
#include "p3/p3_collide.h"
#include "p3/if_phys.h"
#include "p3/if_spawn.h"
#include "p3/if_srv.h"
#include "p3/if_sys.h"
#include "heap.h"
#include "server.h"
#include <stddef.h>
#include "me_ops.h"

extern bmem_manager *force_mm;
extern bmem_manager *accel_mm;


static const float def_volume = 1.0f;
static const float def_weight = 75.0f;
static vec3_t def_extent(2.0f, 2.0f, 2.0f);
static vec3_t def_pos(0.0f, 0.0f, 0.0f);
static vec3_t def_rotate(0.0f, 0.0f, 0.0f);
static bool def_useable;
static bool def_visibility;  // name ours

evalue_def_t object_e::evd_volume = {
	entity_t::last_evalue_def(), "volume", 0, &def_volume, ET_REAL, 1, sizeof(float), -1, offsetof(object_e, mass.volume), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t object_e::evd_weight = {
	&evd_volume, "weight", 0, &def_weight, ET_REAL, 1, sizeof(float), -1, offsetof(object_e, mass.weight), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t object_e::evd_dimensions = {
	&evd_weight, "dimensions", 0, &def_extent, ET_POINT, 1, sizeof(vec3_t), -1, offsetof(object_e, mass.dimensions), -1, -1, NULL,
	ME_POINT, NULL
};

evalue_def_t object_e::evd_position = {
	&evd_dimensions, "position", 0, &def_pos, ET_POINT, 8, sizeof(vec3_t), -1, offsetof(object_e, mass.r_position), -1, -1, NULL,
	ME_POINT, NULL
};

evalue_def_t object_e::evd_rotation = {
	&evd_position, "rotation", 0, &def_rotate, ET_POINT, 1, sizeof(vec3_t), -1, offsetof(object_e, mass.q_rotation), -1, -1, NULL,
	ME_POINT, NULL
};

evalue_def_t object_e::evd_useable = {
	&evd_rotation, "useable", 0, &def_useable, ET_BOOL, 1, sizeof(bool), -1, offsetof(object_e, useable), -1, -1, NULL,
	ME_BOOL, NULL
};

// The destructor is empty; the original registers it with atexit (0x18c60). Names ours.
struct vis_point_t {
	vec3_t pos;
	vis_point_t() : pos(0.0f, 0.0f, 0.0f) {}
	~vis_point_t() {}
};

object_e::object_e()
{
	useable = 0;
	use_vis = def_visibility;
	inside_vis = 0;
	vis_frame = 0xffffffff;
	use_custom_lights = 0;
	custom_light_count = 3;
	run_level = 3;
	mass.weight = 75.0f;
	mass.volume = 1.0f;
	type |= 1;
	client_link = NULL;
	time_stamp = 0.0f;
	forward_speed = 240.0f;
	backward_speed = 60.0f;
	strafe_speed = 60.0f;
	yaw_speed = 120.0f;
	pitch_speed = 120.0f;
	mass.physics = false;
	rotate_speed = 120.0f;
	world = NULL;
	t_frame = 0;
	p_frame = 0;
	t_dirty = 1;
	w_pos_dirty = 1;
	collision_data = NULL;
	cdisp_axial.unify();
	cdisp_active = 0;
	force_table.init_mm(force_mm);
	accel_table.init_mm(accel_mm);
	have_physics_correction = false;
}

evalue_def_t *object_e::get_evalue_root()
{
	return &evd_useable;
}

object_e::~object_e()
{
	force_table.remove_all();
	if (collision_data)
		mem_sys_free(collision_data);
	collision_data = NULL;
}

void object_e::set_delta(const vec3_t &delta)
{
	accel_t accel;
	accel.movement_delta = delta;
	accel.rotation = mass.c_rotation;
	accel.duration = (float)server->loc_tdelta;
	accel_table.set(&accel);
}

void object_e::set_delta_external(const vec3_t &delta, object_e *source)
{
	mass.external_delta += delta;
	if (source) {
		if (!mass.external_object)
			mass.external_object = source;
		else if (mass.external_object->mass.priority < source->mass.priority)
			mass.external_object = source;
	}
}

void object_e::clear_delta()
{
	accel_table.flush();
}

void object_e::set_transforms_dirty()
{
	t_dirty = 1;
	w_pos_dirty = 1;
}

void object_e::copy_parent_transforms()
{
	if (owner) {
		mass.axial.matrix = ((object_e *)owner)->mass.axial.matrix;
		mass.axial.inverse = ((object_e *)owner)->mass.axial.inverse;
	} else {
		mass.axial.matrix.unify();
		mass.axial.inverse.unify();
	}
}

void object_e::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
}

unsigned int object_e::update_transforms()
{
	if (owner) {
		unsigned int frame = ((object_e *)owner)->update_transforms();
		if (!t_dirty && frame == p_frame)
			return t_frame;
		p_frame = frame;
	} else if (!t_dirty) {
		return t_frame;
	}
	copy_parent_transforms();
	update_local_transforms();
	w_pos_dirty = 1;
	t_dirty = 0;
	t_frame++;
	return t_frame;
}

const vec3_t &object_e::get_world_pos()
{
	unsigned int frame = t_frame;
	if (frame != update_transforms() || w_pos_dirty) {
		mult_zero_matrix(&mass.w_position, mass.axial.matrix);
		w_pos_dirty = 0;
	}
	return mass.w_position;
}

void object_e::pre_init()
{
	entity_t::pre_init();
	mass.acked_position = mass.r_position;
}

void object_e::init()
{
	entity_t::init();
	build_collision_data();
	compute_bbox();
	compute_bsphere();
}

void object_e::post_init()
{
	entity_t::post_init();
	if (use_vis)
		srv_vis_insert(server, this);
	if (!use_custom_lights)
		return;
	custom_light_list.init_mm(inventory.get_mm());
	unsigned int count = 0;
	object_e **lights = (object_e **)_alloca(1024 * sizeof(object_e *));
	float *values = (float *)_alloca(1024 * sizeof(float));
	vec3_t pos = get_world_pos();
	spawn_search("s=%d?t=%d", sid, 0x40);
	object_e *light;
	while ((light = (object_e *)spawn_search_get()) != NULL) {
		if (light->owner != server->world)
			continue;
		vec3_t hit;
		if (phys_ray_collide(server, pos, light->get_world_pos(), &hit, NULL, NULL))
			continue;
		vec3_t light_pos;
		light_pos = light->get_world_pos();
		if ((light_pos - pos).length_squared() < (light->mass.bound_radius + mass.bound_radius) * (light->mass.bound_radius + mass.bound_radius)) {
			values[count] = light->mass.get_luminance(vec3_dist(pos, light_pos));
			lights[count] = light;
			count++;
		}
	}
	spawn_search_stop();
	unsigned int best = 0;
	for (unsigned int i = 0; i < custom_light_count; i++) {
		bool found = false;
		for (unsigned int j = 0; j < count; j++) {
			if (values[j] > 0.0f) {
				best = j;
				found = true;
			}
		}
		if (!found)
			break;
		object_e *chosen = lights[best];
		chosen->refs++;
		custom_light_list.insert(chosen);
		values[best] = -1.0f;
	}
}

void object_e::pre_destroy()
{
	if (use_vis)
		srv_vis_remove(server, this);
	if (use_custom_lights) {
		vptrlist_t::node_t *node = custom_light_list.get_first();
		while (node) {
			entity_t *light = (entity_t *)vptrlist_t::get_ptr(node);
			vptrlist_t::node_t *next = custom_light_list.get_next(node);
			light->refs--;
			custom_light_list.remove_pos(node);
			node = next;
		}
	}
	entity_t::pre_destroy();
}

void object_e::handler()
{
	entity_t::handler();
}

void object_e::physics()
{
}

void object_e::physics_correction()
{
}

cdata_t *object_e::link_clist(const vec3_t &, const vec3_t &, const vec3_t &)
{
	return collision_data;
}

void object_e::unlink_clist(cdata_t *)
{
}

void object_e::build_collision_data()
{
	if (collision_data)
		mem_sys_free(collision_data);
	collision_data = (cdata_t *)mem_sys_alloc(sizeof(cdata_t) + 6 * sizeof(vec4_t));
	collision_data->count = 6;
	collision_data->next = NULL;
	collision_data->material_idx = 0;
	collision_data->planes[0].set(0.0f, 1.0f, 0.0f, 0.0f);
	collision_data->planes[1].set(0.0f, -1.0f, 0.0f, 0.0f);
	collision_data->planes[2].set(1.0f, 0.0f, 0.0f, 0.0f);
	collision_data->planes[3].set(-1.0f, 0.0f, 0.0f, 0.0f);
	collision_data->planes[4].set(0.0f, 0.0f, 1.0f, 0.0f);
	collision_data->planes[5].set(0.0f, 0.0f, -1.0f, 0.0f);
}

void object_e::compute_bbox()
{
	mass.bbox.set(mass.dimensions * -1.0f, mass.dimensions);
	mass.bbox.expand();
}

void object_e::compute_bsphere()
{
	mass.bsphere.set(mass.dimensions * -1.0f, 0.0f);
	mass.bsphere.resize(mass.dimensions);
	mass.bsphere.expand();
}

void object_e::to_spawn_point()
{
	int count = 0;
	spawn_search("s=%d?t=%d", sid, 0x400);
	object_e *start;
	while ((start = (object_e *)spawn_search_get()) != NULL) {
		if (!stricmp(start->get_classname(), "player_start"))
			count++;
	}
	spawn_search_stop();
	if (count) {
		int n = (int)floor(sys_rand() * count);
		spawn_search("s=%d?t=%d", sid, 0x400);
		while ((start = (object_e *)spawn_search_get()) != NULL) {
			if (!stricmp(start->get_classname(), "player_start")) {
				if (!n)
					break;
				n--;
			}
		}
		spawn_search_stop();
		mass.r_position = start->mass.r_position;
		mass.c_rotation = start->mass.q_rotation;
	} else {
		error("no startposition found !!!");
		mass.r_position.reset();
	}
}

void object_e::build_camera_matrices(matrix_t *matrix, matrix_t *inverse)
{
	axial_t view;
	view.unify();
	update_transforms();
	view.translate(get_world_pos());
	view.rotate(mass.c_rotation);
	if (cdisp_active) {
		view.mult(&cdisp_axial.matrix, &cdisp_axial.inverse);
		cdisp_axial.unify();
		cdisp_active = 0;
	}
	*matrix = view.matrix;
	*inverse = view.inverse;
}

void object_e::add_camera_displacement(axial_t *displacement)
{
	if (!displacement) {
		cdisp_axial.unify();
		cdisp_active = 0;
		return;
	}
	cdisp_axial.mult(&displacement->matrix, &displacement->inverse);
	cdisp_active = 1;
}

bool object_e::exact_collision(object_e *, const vec3_t &from, const vec3_t &, const vec3_t &, vec3_t *hit, vec4_t *, void **)
{
	*hit = from;
	return true;
}

bool object_e::bv_collision(object_e *, const vec3_t &, const vec3_t &)
{
	return false;
}

bool object_e::ray_test(const vec3_t &from, const vec3_t &to)
{
	vec3_t hit;
	return ray_collide(from, to, &hit, NULL, NULL, NULL);
}

// Helper of our own naming; it differs from vec3_dist_squared of the header in the subtraction, which is written in place.
static inline float dist_squared(const vec3_t &a, const vec3_t &b)
{
	vec3_t d;
	V3_SUB(d, a, b);
	return vec3_dot(d, d);
}

bool object_e::ray_collide(const vec3_t &from, const vec3_t &to, vec3_t *hit, vec4_t *plane, void **, int *material)
{
	bool result = false;
	vec3_t pos;
	pos = get_world_pos();
	vec3_t a, b;
	a.subm(from, pos);
	b.subm(to, pos);
	float yred = mass.dimensions_yred;
	a[1] += yred;
	b[1] += yred;
	vec3_t dim;
	dim = mass.dimensions;
	dim[1] -= (float)fabs(mass.dimensions_yred);
	vec3_t center;
	center = pos;
	center[1] -= yred;
	matrix_t matrix, inverse;
	if (plane)
		create_translation_matrix(&matrix, &inverse, center);

	cdata_t *cdata = link_clist(a, b, dim);
	vec4_t normal;
	vec3_t point;
	float best = dist_squared(a, b) + 10.0f;
	for (; cdata; cdata = cdata->next) {
		if (cdata_clip_vector(cdata, a, b, dim, &point, &normal)) {
			float dist = dist_squared(point, a);
			if (dist < best) {
				best = dist;
				V3_ADD(*hit, point, center);
				if (plane)
					transform_plane(plane, normal, inverse);
				result = true;
			}
		}
	}
	if (material)
		*material = -1;
	return result;
}

bool object_e::clip_vector(object_e *e, cdata_t *cdata, const vec3_t &from, const vec3_t &to, const vec3_t &dim, vec3_t *out, vec4_t *plane, void **)
{
	vec3_t size;
	size = dim;
	vec3_t a;
	a = from;
	vec3_t b;
	b = to;
	float yred = mass.dimensions_yred - (e ? e->mass.dimensions_yred : 0.0f);
	if (e)
		size[1] -= (float)fabs(e->mass.dimensions_yred);
	a[1] += yred;
	b[1] += yred;
	vec3_t total;
	total = mass.dimensions;
	total[1] -= (float)fabs(mass.dimensions_yred);
	total += size;
	bool result = cdata_clip_vector(cdata, a, b, total, out, plane);
	(*out)[1] -= yred;
	return result;
}

bool object_e::clip_point(object_e *e, cdata_t *cdata, const vec3_t &point, const vec3_t &dim)
{
	vec3_t size;
	size = dim;
	vec3_t p;
	p = point;
	float yred = mass.dimensions_yred - (e ? e->mass.dimensions_yred : 0.0f);
	if (e)
		size[1] -= (float)fabs(e->mass.dimensions_yred);
	p[1] += yred;
	vec3_t total;
	total = mass.dimensions;
	total[1] -= (float)fabs(mass.dimensions_yred);
	total += size;
	return cdata_clip_point(cdata, p, total);
}

int object_e::refl_planes(object_e *e, cdata_t *cdata, const vec3_t &from, const vec3_t &dir, const vec3_t &dim, vec4_t *planes, int max)
{
	vec3_t size;
	size = dim;
	float other_yred = e ? e->mass.dimensions_yred : 0.0f;
	float yred = mass.dimensions_yred - other_yred;
	if (e)
		size[1] -= (float)fabs(e->mass.dimensions_yred);
	vec3_t total;
	total = mass.dimensions;
	total[1] = total[1] - (float)fabs(mass.dimensions_yred);
	total += size;
	vec3_t offset(0.0f, yred, 0.0f);
	matrix_t matrix, inverse;
	create_translation_matrix(&matrix, &inverse, offset);
	int num = cdata->count;
	int count = 0;
	vec4_t *p = cdata->planes;
	while (num--) {
		if (point_right(from, *p, total, 1.0f)) {
			if (vec3_dot(*p, dir) <= 0.0f) {
				if (count >= max)
					return -1;
				planes[count++] = *p;
			}
		}
		p++;
	}
	return count;
}

void object_e::clip_delta(vec3_t *)
{
}

void object_e::clip_rotation(quat_t *)
{
}

void object_e::process_input(int)
{
}

void object_e::touch(colldesc_t *)
{
}

void object_e::block(object_e *, object_e *)
{
}

void object_e::damage(object_e *, float)
{
}

void object_e::draw_portals(const vec3_t &pos, bool mirrored)
{
	draw_child_portals(pos, mirrored);
}

void object_e::draw_child_portals(const vec3_t &pos, bool mirrored)
{
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
		if (child->parent_type(0x10000))
			((object_e *)child)->draw_portals(pos, mirrored);
	}
}

unsigned int object_e::vis_samplepoints(const vec3_t **points)
{
	static vis_point_t point;
	*points = &point.pos;
	return 1;
}
