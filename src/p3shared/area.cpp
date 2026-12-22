#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"

// Layout from the four functions below; member names are ours.
class bsp_entry_t {
public:
	struct face_t {
		vec4_t value;
		vec4_t orig;
	};
	vec4_t plane;
	int count;  // number of faces, 0: inner node
	int left;   // child offsets from this entry
	int right;
	bsp_entry_t *get_left() { return (bsp_entry_t *)((char *)this + left); }
	bsp_entry_t *get_right() { return (bsp_entry_t *)((char *)this + right); }
	face_t *get_faces() { return count ? (face_t *)(this + 1) : 0; }
};

bool area_inside(bsp_entry_t *e, const vec3_t &p)
{
	while (!e->count) {
		if (point_left(p, e->plane))
			e = e->get_left();
		else
			e = e->get_right();
	}
	int n = e->count;
	bsp_entry_t::face_t *face = e->get_faces();
	while (n) {
		n--;
		if (point_left(p, face->orig, -0.5f))
			return false;
		face++;
	}
	return true;
}

bool area_ref_inside(bsp_entry_t *e, const vec3_t &p)
{
	int n = e->count;
	if (!n) {
		if (point_left(p, e->plane))
			return area_inside(e->get_left(), p);
		return area_inside(e->get_right(), p);
	}
	bsp_entry_t::face_t *face = (bsp_entry_t::face_t *)(e + 1);
	while (n) {
		n--;
		if (point_left(p, face->orig, -0.5f))
			return false;
		face++;
	}
	return true;
}

float area_dist(bsp_entry_t *e, const vec3_t &a, const vec3_t &b)
{
	vec3_t from, to;
	if (!e->count) {
		vec3_t q;
		if (compute_limited_plane_intersection(a, b, e->plane, &q, 0.0f)) {
			if (point_left(a, e->plane))
				return area_dist(e->get_left(), a, q) + area_dist(e->get_right(), q, b);
			return area_dist(e->get_right(), a, q) + area_dist(e->get_left(), q, b);
		}
		if (point_left(a, e->plane))
			return area_dist(e->get_left(), a, b);
		return area_dist(e->get_right(), a, b);
	}
	from = a;
	to = b;
	int n = e->count;
	bsp_entry_t::face_t *face = (bsp_entry_t::face_t *)(e + 1);
	while (n) {
		n--;
		int s0 = point_side(from, face->orig);
		vec3_t q;
		int s1 = point_side(to, face->orig);
		if (s0 < 0 && s1 < 0)
			return 0.0f;
		if (s0 > 0 && s1 > 0) {
			face = (bsp_entry_t::face_t *)&face->orig;  // sic: one vec4_t, not one face
			continue;
		}
		if (compute_edge_plane_intersection(from, to, face->orig, &q, 0.1f)) {
			if (s0 > 0)
				to = q;
			else
				from = q;
		}
		face++;
	}
	return sqrt_rgh(vec3_dist_squared(from, to));
}

void area_transform(bsp_entry_t *e, matrix_t *m)
{
	while (!e->count) {
		area_transform(e->get_left(), m);
		e = e->get_right();
	}
	int n = e->count;
	bsp_entry_t::face_t *face = e->get_faces();
	while (n) {
		transform_plane(&face->value, face->orig, *m);
		face++;
		n--;
	}
}
