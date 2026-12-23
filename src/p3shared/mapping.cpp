// Texture mapping of a face: axes, origin and extent in texture units. File name and local names: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_mesh.h"
#include <math.h>

void compute_mapping_vectors(vface_t *face, vec3_t *pos, float scale_x, float scale_y, bool flip_x, bool flip_y, float angle, vec3_t *, vec3_t *origin,
	vec3_t *out_x, vec3_t *out_y, int *left, int *top, int *width, int *height, vec3_t *normal)
{
	vec3_t x, y, n, d, rotation;
	axial_t axes, inverse;
	if (normal)
		n = *normal;
	else if (face)
		n = face->normal;
	else
		return;
	n.normalize();
	n.get_system(&x, &y);
	if (angle != 0.0f) {
		matrix_t m;
		axes.set(x, n, y);
		inverse.set(x, n, y);
		transpose_matrix(&inverse.matrix);
		create_rotation_matrix(&m, NULL, rotation.set(0.0f, angle, 0.0f));
		mult_matrix_matrix(&m, axes.matrix, m);
		mult_matrix_matrix(&m, m, inverse.matrix);
		m.mult_point(&x);
		m.mult_point(&y);
	}
	x.mul(scale_x);
	y.mul(scale_y);
	if (flip_x)
		x.negate();
	if (flip_y)
		y.negate();
	*out_x = x;
	*out_y = y;
	if (!face) {
		*origin = *pos;
		return;
	}
	vec2_t min, max;
	vec3_t p;
	float s, t, distance;
	p = *face->points[0] + face->offset;
	d.subm(p, *pos);
	solve_formulas(x, y, n, d, &s, &t, &distance);
	min = max.set(s, t);
	for (unsigned int i = 1; i < face->point_count; i++) {
		p = *face->points[i] + face->offset;
		d.subm(p, *pos);
		solve_formulas(x, y, n, d, &s, &t, &distance);
		min[0] = V_MIN(s, min[0]);
		min[1] = V_MIN(t, min[1]);
		max[0] = V_MAX(s, max[0]);
		max[1] = V_MAX(t, max[1]);
	}
	double s0 = floor(min[0]);
	double t0 = floor(min[1]);
	double s1 = floor(max[0]);
	double t1 = floor(max[1]);
	*left = (int)s0;
	*top = (int)t0;
	*width = (int)floor(s1 - s0);
	*height = (int)floor(t1 - t0);
	*origin = *pos + x * min[0] + y * min[1];
	get_plane_normal_point(*origin, face->plane, origin, NULL);
	*origin += face->offset;
}
