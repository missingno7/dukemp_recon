// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"

bool vec3_t::get_trivial_system(vec3_t *a, vec3_t *b)
{
	vec3_t x(1.0f, 0.0f, 0.0f);
	vec3_t y(0.0f, 1.0f, 0.0f);
	vec3_t z(0.0f, 0.0f, 1.0f);
	float c = (float)vec3_cos(*this, x);
	if (fabs(c) >= 0.0707f) {
		*a = z;
		*b = y;
		if (c < 0.0f)
			a->mul(-1.0f);
		return true;
	}
	c = (float)vec3_cos(*this, y);
	if (fabs(c) >= 0.0707f) {
		*a = x;
		*b = z;
		if (c < 0.0f)
			a->mul(-1.0f);
		return true;
	}
	c = (float)vec3_cos(*this, z);
	if (fabs(c) >= 0.0707f) {
		*a = x;
		*b = y;
		if (c >= 0.0f)
			a->mul(-1.0f);
		return true;
	}
	return false;
}

void vec3_t::get_nearest_axis(vec3_t *a)
{
	static vec3_t axis_list[3] = { vec3_t(0.0f, 1.0f, 0.0f), vec3_t(1.0f, 0.0f, 0.0f), vec3_t(0.0f, 0.0f, 1.0f) };
	float best = 0.0f;
	float c = 0.0f;
	bool found = false;
	for (int i = 0; i < 3; i++) {
		c = (float)fabs(vec3_cos(*this, axis_list[i]));
		if (!found) {
			*a = axis_list[i];
			found = true;
			best = c;
		} else if (c > best) {
			*a = axis_list[i];
			best = c;
		}
	}
	if (vec3_dot(*this, *a) < 0.0f)
		*a = *a * -1.0f;
}

void vec3_t::get_system(vec3_t *a, vec3_t *b)
{
	static vec3_t up_vector(0.0f, 1.0f, 0.0f);
	static vec3_t side(1.0f, 0.0f, 0.0f);
	if (fabs(vec3_cos(up_vector, *this)) < 0.01f) {
		a->cross_product(up_vector, *this);
		b->cross_product(*this, *a);
	} else {
		a->cross_product(side, *this);
		b->cross_product(*this, *a);
	}
	a->normalize();
	b->normalize();
}

vec3_t &vec3_t::rotate(const vec3_t &ypr)
{
	vec3_rotate(this, *this, ypr);
	return *this;
}

vec3_t &vec3_t::rotatem(const vec3_t &v, const vec3_t &ypr)
{
	vec3_rotate(this, v, ypr);
	return *this;
}

vec3_t &vec3_t::rotate_delta(const vec3_t &delta)
{
	vec3_t r[4];
	cartes_2_ypr(&r[0], *this);
	r[1][0] = 0.0f;
	r[1][1] = -r[0][1];
	r[1][2] = 0.0f;
	r[2][0] = delta[0];
	r[2][1] = 0.0f;
	r[2][2] = 0.0f;
	r[3][0] = 0.0f;
	r[3][1] = r[0][1] + delta[1];
	r[3][2] = 0.0f;
	rotate(r[1]);
	rotate(r[2]);
	rotate(r[3]);
	return *this;
}
