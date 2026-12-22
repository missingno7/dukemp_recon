#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"

void bsphere_t::expand()
{
	radius *= 1.01f;
	radsqr = radius * radius;
}

void bsphere_t::set(const vec3_t &c, float r)
{
	center = c;
	radius = r;
	radsqr = radius * radius;
}

void bsphere_t::resize(const vec3_t &p)
{
	vec3_t d;
	d = p - center;
	float l = vec3_dot(d, d);
	if (l > radsqr) {
		d.normalize();
		center -= d * radius;
		center += p;
		center /= 2.0f;
		radius = (float)sqrt(l) + radius;
		radius /= 2.0f;
		radsqr = radius * radius;
	}
}

void bsphere_t::resize(const vec3_t &p, float r)
{
	vec3_t d;
	if (center.dist(p) + r > radius) {
		d = (p - center).normalize();
		center = (center + p + d * (r - radius)) * 0.5f;
		radius = center.dist(p + d * r);
	}
}

void bsphere_t::transform(matrix_t *m)
{
	mult_point_matrixf(&t_center, &center, m, 1, sizeof(vec3_t), sizeof(vec3_t));
}

bool bsphere_t::overlap(bsphere_t *s)
{
	if (vec3_dist_squared(center, s->t_center) <= radsqr + s->radsqr + 2.0f * radius * s->radius)
		return true;
	return false;
}
