#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"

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
	r[0] = data[3] * q[0] + data[0] * q[3] - data[2] * q[1] + data[1] * q[2];
	r[1] = data[3] * q[1] + data[1] * q[3] + data[2] * q[0] - data[0] * q[2];
	r[2] = data[3] * q[2] + data[2] * q[3] - data[1] * q[0] + data[0] * q[1];
	r[3] = data[3] * q[3] - data[0] * q[0] - data[1] * q[1] - data[2] * q[2];
	return r;
}

bool quat_t::operator==(const quat_t &q) const
{
	if (q[0] == data[0] && q[1] == data[1] && q[2] == data[2] && q[3] == data[3])
		return true;
	return false;
}

inline quat_t &quat_t::operator+=(const quat_t &q)
{
	data[0] += q[0];
	data[1] += q[1];
	data[2] += q[2];
	data[3] += q[3];
	return *this;
}

inline quat_t &quat_t::operator-=(const quat_t &q)
{
	data[0] -= q[0];
	data[1] -= q[1];
	data[2] -= q[2];
	data[3] -= q[3];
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
	float l = sqrt(data[0] * data[0] + data[1] * data[1] + data[2] * data[2] + data[3] * data[3]);
	if (l > 0.0f) {
		data[0] /= l;
		data[1] /= l;
		data[2] /= l;
		data[3] /= l;
	}
	return *this;
}

quat_t &quat_t::invert()
{
	data[0] = -data[0];
	data[1] = -data[1];
	data[2] = -data[2];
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
	return *this = b * a;
}

quat_t &quat_t::rmul(const quat_t &a, const quat_t &b)
{
	return *this = a * b;
}

quat_t &quat_t::rdiv(const quat_t &a, const quat_t &b)
{
	quat_t inv;
	inv = b;
	inv.invert();
	return *this = a * inv;
}

quat_t &quat_t::set(const vec3_t &axis, float angle)
{
	float a = DEG2RAD(angle * 0.5f);
	float s = sinf(a);
	((vec3_t *)this)->set(axis[0] * s, axis[1] * s, axis[2] * s);
	data[3] = cosf(a);
	return *this;
}

quat_t &quat_t::set_ypr(const vec3_t &ypr)
{
	quat_t qy, qp, qr;
	qy.set(vec3_t(0.0f, 1.0f, 0.0f), ypr[1]);
	qp.set(vec3_t(1.0f, 0.0f, 0.0f), ypr[0]);
	qr.set(vec3_t(0.0f, 0.0f, 1.0f), ypr[2]);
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
