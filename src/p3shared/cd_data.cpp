// Convex volumes given by their planes.
#define P3_API __declspec(dllexport)
#include "p3/p3_collide.h"
#include "p3/p3_entity.h"
#include "heap.h"

bool cdata_clip_vector(cdata_t *data, const vec3_t &from, const vec3_t &to, const vec3_t &box, vec3_t *out, vec4_t *plane)
{
	vec3_t a, b, hit;
	bool result = true;
	a = from;
	b = to;
	unsigned int n = data->count;
	vec4_t *p = data->planes;
	while (n--) {
		int sa = point_side(a, *p, box);
		int sb = point_side(b, *p, box);
		if (sb * sa < 0) {
			compute_limited_plane_intersection_c(a, b, *p, &hit, box, 0.0f);
			if (sa < 0)
				b = hit;
			else {
				a = hit;
				if (plane)
					*plane = *p;
			}
		} else if (sa >= 0 && sb >= 0) {
			result = false;
			break;
		}
		p++;
	}
	if (result)
		*out = a;
	return result;
}

bool cdata_clip_point(cdata_t *data, const vec3_t &pos, const vec3_t &box)
{
	unsigned int n = data->count;
	if (n) {
		vec4_t *plane = data->planes;
		unsigned int inside = 0;
		while (n--) {
			if (point_left(pos, *plane, box))
				inside++;
			plane++;
		}
		if (inside == data->count)
			return true;
	}
	return false;
}
