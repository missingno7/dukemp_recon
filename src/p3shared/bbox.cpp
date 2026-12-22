#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"
#include <string.h>

void bbox_t::set(const vec3_t &_min, const vec3_t &_max)
{
	min = _min;
	max = _max;
}

void bbox_t::set(float x0, float y0, float z0, float x1, float y1, float z1)
{
	min.set(x0, y0, z0);
	max.set(x1, y1, z1);
}

void bbox_t::resize(const vec3_t &v)
{
	for (int i = 0; i < 3; i++) {
		if (v[i] < min[i])
			min[i] = v[i];
		if (v[i] > max[i])
			max[i] = v[i];
	}
}

void bbox_t::expand()
{
	points[0].set(min[0], min[1], min[2]);
	points[1].set(min[0], min[1], max[2]);
	points[2].set(max[0], min[1], min[2]);
	points[3].set(max[0], min[1], max[2]);
	points[4].set(min[0], max[1], min[2]);
	points[5].set(min[0], max[1], max[2]);
	points[6].set(max[0], max[1], min[2]);
	points[7].set(max[0], max[1], max[2]);
	points_compute_equation(points[0], points[2], points[1], &planes[0].orig, 0.0f);
	points_compute_equation(points[4], points[5], points[6], &planes[1].orig, 0.0f);
	points_compute_equation(points[1], points[5], points[0], &planes[2].orig, 0.0f);
	points_compute_equation(points[3], points[7], points[1], &planes[3].orig, 0.0f);
	points_compute_equation(points[2], points[6], points[3], &planes[4].orig, 0.0f);
	points_compute_equation(points[0], points[4], points[2], &planes[5].orig, 0.0f);
}

void bbox_t::transform(matrix_t *m)
{
	int i, j;
	for (i = 0; i < 8; i++)
		mult_point_matrixf(&transformed[i], &points[i], m, 1, sizeof(vec3_t), sizeof(vec3_t));
	for (i = 0; i < 6; i++)
		transform_plane(&planes[i].value, planes[i].orig, *m);
	for (i = 0; i < 8; i++) {
		vec3_t *p = &transformed[i];
		if (i == 0) {
			t_min = t_max = *p;
		} else {
			for (j = 0; j < 3; j++) {
				if ((*p)[j] < t_min[j])
					t_min[j] = (*p)[j];
				if ((*p)[j] > t_max[j])
					t_max[j] = (*p)[j];
			}
		}
	}
}

void bbox_t::transform_base(matrix_t *m)
{
	transform(m);
	min = t_min;
	max = t_max;
	memcpy(points, transformed, sizeof(points));
}

bool bbox_t::inside(vec3_t &p)
{
	if (min[0] <= p[0] && max[0] >= p[0] && min[1] <= p[1] && max[1] >= p[1] && min[2] <= p[2] && max[2] >= p[2])
		return true;
	return false;
}

bool bbox_t::inside_trans(vec3_t &p)
{
	if (t_min[0] <= p[0] && t_max[0] >= p[0] && t_min[1] <= p[1] && t_max[1] >= p[1] && t_min[2] <= p[2] && t_max[2] >= p[2])
		return true;
	return false;
}

bool bbox_t::overlap(bbox_t *b)
{
	for (int i = 0; i < 8; i++)
		if (!inside(b->transformed[i]))
			return false;
	return true;
}

bool bbox_t::overlap_trans(bbox_t *b)
{
	for (int i = 0; i < 8; i++)
		if (!inside_trans(b->transformed[i]))
			return false;
	return true;
}

bool bbox_t::intersect(bbox_t *b)
{
	for (int i = 0; i < 8; i++)
		if (inside(b->transformed[i]))
			return true;
	return false;
}

bool bbox_t::intersect_trans(bbox_t *b)
{
	for (int i = 0; i < 8; i++)
		if (inside_trans(b->transformed[i]))
			return true;
	return false;
}

bbox_t &bbox_t::operator=(bbox_t &b)
{
	memcpy(this, &b, sizeof(bbox_t));
	return *this;
}
