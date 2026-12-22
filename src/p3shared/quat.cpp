#include <math.h>
#include "p3math.h"

quat_t &quat_t::operator*=(const quat_t &q)
{
	*this = *this * q;
	return *this;
}

quat_t &quat_t::operator/=(const quat_t &q)
{
	*this = *this / q;
	return *this;
}

quat_t quat_t::operator/(const quat_t &q) const
{
	quat_t r;
	r = q;
	r.invert();
	r *= *this;
	return r;
}

quat_t quat_t::operator*(const quat_t &q) const
{
	quat_t r;
	r.x = w * q[0] + x * q[3] - z * q[1] + y * q[2];
	r.y = w * q[1] + y * q[3] + z * q[0] - x * q[2];
	r.z = w * q[2] + z * q[3] - y * q[0] + x * q[1];
	r.w = w * q[3] - x * q[0] - y * q[1] - z * q[2];
	return r;
}

bool quat_t::operator==(const quat_t &q) const
{
	if (q.x == x && q.y == y && q.z == z && q.w == w)
		return true;
	return false;
}

inline quat_t &quat_t::operator+=(const quat_t &q)
{
	x += q[0];
	y += q[1];
	z += q[2];
	w += q[3];
	return *this;
}

inline quat_t &quat_t::operator-=(const quat_t &q)
{
	x -= q[0];
	y -= q[1];
	z -= q[2];
	w -= q[3];
	return *this;
}

quat_t quat_t::operator+(const quat_t &q) const
{
	quat_t r(*this);
	r += q;
	return r;
}

quat_t quat_t::operator-(const quat_t &q) const
{
	quat_t r(*this);
	r -= q;
	return r;
}

quat_t &quat_t::normalize()
{
	float l = sqrtf(x * x + y * y + z * z + w * w);
	if (l > 0.0f) {
		l = 1.0f / l;
		x *= l;
		y *= l;
		z *= l;
		w *= l;
	}
	return *this;
}

quat_t &quat_t::invert()
{
	x = -x;
	y = -y;
	z = -z;
	return *this;
}

quat_t quat_t::get_delta(const quat_t &q)
{
	quat_t r;
	r = *this;
	r.invert();
	r *= q;
	return r;
}

quat_t &quat_t::lmul(const quat_t &a, const quat_t &b)
{
	*this = b * a;
	return *this;
}

quat_t &quat_t::rmul(const quat_t &a, const quat_t &b)
{
	*this = a * b;
	return *this;
}

quat_t &quat_t::rdiv(const quat_t &a, const quat_t &b)
{
	quat_t inv;
	inv = b;
	inv.invert();
	*this = a * inv;
	return *this;
}

quat_t &quat_t::set(const vec3_t &axis, float angle)
{
	float a = DEG2RAD(angle * 0.5f);
	float s = sinf(a);
	((vec3_t *)this)->set(axis.x * s, axis.y * s, axis.z * s);
	w = cosf(a);
	return *this;
}

quat_t &quat_t::set_ypr(const vec3_t &ypr)
{
	quat_t qy, qp, qr;
	qy.set(vec3_t(0.0f, 1.0f, 0.0f), ypr.y);
	qp.set(vec3_t(1.0f, 0.0f, 0.0f), ypr.x);
	qr.set(vec3_t(0.0f, 0.0f, 1.0f), ypr.z);
	*this = qr * qp * qy;
	return *this;
}

quat_t &quat_t::set_cartes(const vec3_t &dir)
{
	vec3_t ypr;
	cartes_2_ypr(&ypr, dir);
	set_ypr(ypr);
	return *this;
}

void quat_t::get_cartes(vec3_t *dir)
{
	static vec3_t axis(0.0f, 0.0f, 1.0f);
	matrix_t m;
	get_matrix(&m);
	mult_point_matrix(dir, &axis, &m, 1, sizeof(vec3_t), sizeof(vec3_t));
}

vec3_t quat_t::get_ypr()
{
	vec3_t r;
	get_ypr(&r);
	return r;
}

vec3_t quat_t::get_cartes()
{
	vec3_t r;
	get_cartes(&r);
	return r;
}

quat_t &quat_t::squad(const quat_t &a, const quat_t &b, const quat_t &ta, const quat_t &tb, float t)
{
	quat_t p, q;
	p.slerp_noinv(a, b, t);
	q.slerp_noinv(ta, tb, t);
	return slerp_noinv(p, q, 2.0f * t * (1.0f - t));
}
