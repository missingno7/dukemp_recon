#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"

quat_t &quat_t::operator*=(const quat_t &q)
{
	return *this = *this * q;
}

quat_t &quat_t::operator/=(const quat_t &q)
{
	return *this = *this / q;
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
	r[0] = data[0] * q[3] + data[3] * q[0] - data[2] * q[1] + data[1] * q[2];
	r[1] = data[1] * q[3] + data[3] * q[1] + data[2] * q[0] - data[0] * q[2];
	r[2] = data[2] * q[3] + data[3] * q[2] - data[1] * q[0] + data[0] * q[1];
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
	r[0] += q[0];
	r[1] += q[1];
	r[2] += q[2];
	r[3] += q[3];
	return r;
}

quat_t quat_t::operator-(const quat_t &q) const
{
	quat_t r(*this);
	r[0] -= q[0];
	r[1] -= q[1];
	r[2] -= q[2];
	r[3] -= q[3];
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
	float s = (float)sin(DEG2RAD(angle * 0.5f));
	float c = (float)cos(DEG2RAD(angle * 0.5f));
	set(axis[0] * s, axis[1] * s, axis[2] * s, c);
	return *this;
}

quat_t &quat_t::set_ypr(const vec3_t &ypr)
{
	quat_t qy, qp, qr;
	qy.set(vec3_t(0.0f, 1.0f, 0.0f), ypr[1]);
	qp.set(vec3_t(1.0f, 0.0f, 0.0f), ypr[0]);
	qr.set(vec3_t(0.0f, 0.0f, 1.0f), ypr[2]);
	return *this = qr * qp * qy;
}

quat_t &quat_t::set_cartes(const vec3_t &dir)
{
	vec3_t ypr;
	cartes_2_ypr(&ypr, dir);
	set_ypr(ypr);
	return *this;
}

quat_t &quat_t::set_matrix(const matrix_t &m)
{
	float s;
	float t = m(0, 0) + m(1, 1) + m(2, 2) + 1.0f;
	if (t > 0.0f) {
		s = 0.5f / (float)sqrt(t);
		data[0] = (m(2, 1) - m(1, 2)) * s;
		data[1] = (m(0, 2) - m(2, 0)) * s;
		data[2] = (m(1, 0) - m(0, 1)) * s;
		data[3] = 0.25f / s;
	} else if (m(0, 0) >= m(1, 1) && m(0, 0) >= m(2, 2)) {
		s = (float)sqrt(1.0f + m(0, 0) - m(1, 1) - m(2, 2)) * 2.0f;
		s = 1.0f / s;
		data[0] = 0.5f * s;
		data[1] = (m(0, 1) + m(1, 0)) * s;
		data[2] = (m(0, 2) + m(2, 0)) * s;
		data[3] = (m(1, 2) + m(2, 1)) * s;
	} else if (m(1, 1) >= m(2, 2)) {
		s = (float)sqrt(1.0f + m(1, 1) - m(0, 0) - m(2, 2)) * 2.0f;
		s = 1.0f / s;
		data[0] = (m(0, 1) + m(1, 0)) * s;
		data[1] = 0.5f * s;
		data[2] = (m(1, 2) + m(2, 1)) * s;
		data[3] = (m(0, 2) + m(2, 0)) * s;
	} else {
		s = (float)sqrt(1.0f + m(2, 2) - m(0, 0) - m(1, 1)) * 2.0f;
		s = 1.0f / s;
		data[0] = (m(0, 2) + m(2, 0)) * s;
		data[1] = (m(1, 1) + m(2, 1)) * s;  // sic: the original reads (1, 1), not (1, 2)
		data[2] = 0.5f * s;
		data[3] = (m(0, 1) + m(1, 0)) * s;
	}
	return *this;
}

void quat_t::get_ypr(vec3_t *ypr)
{
	matrix_t mat;
	float x, y, z;
	get_matrix(&mat);
	z = (float)RAD2DEG(asin(-mat(0, 1)));
	if (z < 90.0f) {
		if (z > -90.0f) {
			x = (float)RAD2DEG(atan2(mat(2, 1), mat(1, 1)));
			y = (float)RAD2DEG(atan2(mat(0, 2), mat(0, 0)));
		} else {
			x = (float)RAD2DEG(-atan2(-mat(2, 0), mat(2, 2)));
			y = 0.0f;
		}
	} else {
		x = (float)RAD2DEG(atan2(-mat(2, 0), mat(2, 2)));
		y = 0.0f;
	}
	ypr->set(x, y, z);
}

void quat_t::get_cartes(vec3_t *dir)
{
	static vec3_t axis(0.0f, 0.0f, 1.0f);
	matrix_t m;
	get_matrix(&m);
	m.mult_point(dir, axis);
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

quat_t &quat_t::log(const quat_t &q)
{
	float a = (float)acos(q.data[3]);
	float s = (float)sin(a);
	data[3] = 0.0f;
	if (s > 0.0f) {
		data[0] = q[0] * a / s;
		data[1] = q[1] * a / s;
		data[2] = q[2] * a / s;
	} else {
		data[0] = data[1] = data[2] = 0.0f;
	}
	return *this;
}

quat_t &quat_t::exp(const quat_t &q)
{
	float a = (float)sqrt(q.data[0] * q.data[0] + q.data[1] * q.data[1] + q.data[2] * q.data[2]);
	float s = (float)sin(a);
	float c = (float)cos(a);
	data[3] = c;
	if (a > 0.0f) {
		data[0] = s * q.data[0] / a;
		data[1] = s * q.data[1] / a;
		data[2] = s * q.data[2] / a;
	} else {
		data[0] = data[1] = data[2] = 0.0f;
	}
	return *this;
}

quat_t &quat_t::slerp(const quat_t &a, const quat_t &b, float t)
{
	quat_t to;
	double omega, cosom, sinom, scale0, scale1;
	cosom = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
	if (cosom < 0.0) {
		cosom = -cosom;
		to[0] = -b[0];
		to[1] = -b[1];
		to[2] = -b[2];
		to[3] = -b[3];
	} else {
		to[0] = b[0];
		to[1] = b[1];
		to[2] = b[2];
		to[3] = b[3];
	}
	if (1.0 - cosom > 0.0001f) {
		omega = acos(cosom);
		sinom = sin(omega);
		scale0 = sin((1.0 - t) * omega) / sinom;
		scale1 = sin(t * omega) / sinom;
	} else {
		scale0 = 1.0f - t;
		scale1 = t;
	}
	data[0] = (float)(scale0 * a[0] + scale1 * to[0]);
	data[1] = (float)(scale0 * a[1] + scale1 * to[1]);
	data[2] = (float)(scale0 * a[2] + scale1 * to[2]);
	data[3] = (float)(scale0 * a[3] + scale1 * to[3]);
	return *this;
}

quat_t &quat_t::slerp_noinv(const quat_t &a, const quat_t &b, float t)
{
	float scale0, scale1;
	float cosom = a.data[0] * b.data[0] + a.data[1] * b.data[1] + a.data[2] * b.data[2] + a.data[3] * b.data[3];
	if (cosom > -0.95f && cosom < 0.95f) {
		float omega = (float)acos(cosom);
		float sinom = (float)sin(omega);
		scale1 = (float)sin(omega * t) / sinom;
		scale0 = (float)sin((1.0f - t) * omega) / sinom;
	} else {
		scale0 = t;
		scale1 = 1.0f - t;
	}
	data[0] = a[0] * scale0 + b[0] * scale1;
	data[1] = a[1] * scale0 + b[1] * scale1;
	data[2] = a[2] * scale0 + b[2] * scale1;
	data[3] = a[3] * scale0 + b[3] * scale1;
	return *this;
}

quat_t &quat_t::squad(const quat_t &a, const quat_t &b, const quat_t &ta, const quat_t &tb, float t)
{
	quat_t p, q;
	p.slerp_noinv(a, b, t);
	q.slerp_noinv(ta, tb, t);
	return slerp_noinv(p, q, 2.0f * t * (1.0f - t));
}

quat_t &quat_t::spline(const quat_t &prev, const quat_t &cur, const quat_t &next)
{
	quat_t q, l1, l2;
	q.set(-cur[0], -cur[1], -cur[2], cur[3]);
	l1.log(prev * q);
	l2.log(next * q);
	q = l1 + l2;
	float s = -0.25f;
	q.exp(quat_t(q[0] * s, q[1] * s, q[2] * s, q[3] * s));
	*this = q * cur;
	return *this;
}

void quat_t::get_matrix(matrix_t *m) const
{
	float wx, wy, wz, xx, yy, yz, xy, xz, zz, x2, y2, z2;
	x2 = data[0] + data[0];
	xx = data[0] * x2;
	wx = data[3] * x2;
	y2 = data[1] + data[1];
	wy = data[3] * y2;
	yy = data[1] * y2;
	xy = data[0] * y2;
	z2 = data[2] + data[2];
	xz = data[0] * z2;
	yz = data[1] * z2;
	zz = data[2] * z2;
	wz = data[3] * z2;
	(*m)[0] = 1.0f - (yy + zz);
	(*m)[1] = xy - wz;
	(*m)[2] = wy + xz;
	(*m)[3] = 0.0f;
	(*m)[4] = wz + xy;
	(*m)[5] = 1.0f - (xx + zz);
	(*m)[6] = yz - wx;
	(*m)[7] = 0.0f;
	(*m)[8] = xz - wy;
	(*m)[9] = wx + yz;
	(*m)[10] = 1.0f - (xx + yy);
	(*m)[11] = 0.0f;
	(*m)[12] = 0.0f;
	(*m)[13] = 0.0f;
	(*m)[14] = 0.0f;
	(*m)[15] = 1.0f;
}

void quat_t::get_imatrix(matrix_t *m) const
{
	float wx, wy, wz, xx, yy, yz, xy, xz, zz, x2, y2, z2;
	x2 = -data[0] - data[0];
	xx = -data[0] * x2;
	wx = data[3] * x2;
	y2 = -data[1] - data[1];
	wy = data[3] * y2;
	yy = -data[1] * y2;
	xy = -data[0] * y2;
	z2 = -data[2] - data[2];
	xz = -data[0] * z2;
	yz = -data[1] * z2;
	zz = -data[2] * z2;
	wz = data[3] * z2;
	(*m)[0] = 1.0f - (yy + zz);
	(*m)[1] = xy - wz;
	(*m)[2] = wy + xz;
	(*m)[3] = 0.0f;
	(*m)[4] = wz + xy;
	(*m)[5] = 1.0f - (xx + zz);
	(*m)[6] = yz - wx;
	(*m)[7] = 0.0f;
	(*m)[8] = xz - wy;
	(*m)[9] = wx + yz;
	(*m)[10] = 1.0f - (xx + yy);
	(*m)[11] = 0.0f;
	(*m)[12] = 0.0f;
	(*m)[13] = 0.0f;
	(*m)[14] = 0.0f;
	(*m)[15] = 1.0f;
}
