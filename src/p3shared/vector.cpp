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
	static vec3_t axes[3] = { vec3_t(0.0f, 1.0f, 0.0f), vec3_t(1.0f, 0.0f, 0.0f), vec3_t(0.0f, 0.0f, 1.0f) };
	float best = 0.0f;
	float c = 0.0f;
	bool found = false;
	for (int i = 0; i < 3; i++) {
		c = (float)fabs(vec3_cos(*this, axes[i]));
		if (!found) {
			*a = axes[i];
			found = true;
			best = c;
		} else if (c > best) {
			*a = axes[i];
			best = c;
		}
	}
	if (vec3_dot(*this, *a) < 0.0f)
		*a = *a * -1.0f;
}

void vec3_t::get_system(vec3_t *a, vec3_t *b)
{
	static vec3_t up(0.0f, 1.0f, 0.0f);
	static vec3_t side(1.0f, 0.0f, 0.0f);
	if (fabs(vec3_cos(up, *this)) < 0.01f) {
		a->cross_product(up, *this);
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

// Default (portable) targets of the vec3 function pointers, installed by p3d_init_cpu_trampoline; names as in matrix.cpp.

void __fastcall default_vec3_mag(float *r, const vec3_t &v)
{
	*r = sqrt_acc(vec3_dot(v, v));
}

void __fastcall default_vec3_mag_rgh(float *r, const vec3_t &v)
{
	*r = sqrt_rgh(vec3_dot(v, v));
}

// sic: this is b x a.
void __fastcall default_vec3_cross(vec3_t *r, const vec3_t &a, const vec3_t &b)
{
	(*r)[0] = a[2] * b[1] - a[1] * b[2];
	(*r)[1] = a[0] * b[2] - a[2] * b[0];
	(*r)[2] = a[1] * b[0] - a[0] * b[1];
}

// 0: same length, 1: a is longer, 2: b is longer.
int __fastcall default_vec3_cmp_mag(const vec3_t &a, const vec3_t &b)
{
	float la = vec3_dot(a, a);
	float lb = vec3_dot(b, b);
	if (la == lb)
		return 0;
	if (la > lb)
		return 1;
	return 2;
}

int __fastcall default_vec3_cmp(const vec3_t &a, const vec3_t &b)
{
	if (a[0] == b[0] && a[1] == b[1] && a[2] == b[2])
		return 0;
	return 1;
}

void __fastcall default_vec3_normalize_fast(vec3_t *r, const vec3_t &v)
{
	float l = sqrt_acc(vec3_dot(v, v));
	if (l != 0.0f) {
		l = recip_acc(l);
		(*r)[0] = v[0] * l;
		(*r)[1] = v[1] * l;
		(*r)[2] = v[2] * l;
	}
}

void __fastcall default_vec3_rotate(vec3_t *r, const vec3_t &v, const vec3_t &ypr)
{
	float s0 = t_sin_d(ypr[0]);
	float c0 = t_cos_d(ypr[0]);
	float s1 = t_sin_d(ypr[1]);
	float c1 = t_cos_d(ypr[1]);
	float s2 = t_sin_d(ypr[2]);
	float c2 = t_cos_d(ypr[2]);
	float x, y, z;
	*r = v;
	x = v[0];
	y = v[1];
	(*r)[1] = y * c2 - x * s2;
	(*r)[0] = x * c2 + y * s2;
	y = (*r)[1];
	z = (*r)[2];
	(*r)[2] = y * s0 - z * c0;
	(*r)[1] = y * c0 + z * s0;
	x = (*r)[0];
	z = (*r)[2];
	(*r)[2] = x * s1 - z * c1;
	(*r)[0] = z * s1 + x * c1;
}
