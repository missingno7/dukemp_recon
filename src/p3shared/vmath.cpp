#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"
#include "p3/p3_system.h"
#include "p3/p3_asm.h"
#include <float.h>

// Helper names in this file are ours.

static inline float min_f(float a, float b) { return a < b ? a : b; }
static inline float max_f(float a, float b) { return a > b ? a : b; }
static inline double max_d(double a, double b) { return a > b ? a : b; }
static inline float clamp_f(float x, float lo, float hi)
{
	if (x < lo)
		return lo;
	if (x > hi)
		return hi;
	return x;
}

void sincos(double angle, double *s, double *c)
{
	__asm {
		fld angle
		mov eax, s
		mov edx, c
		fsincos
		fstp qword ptr [edx]
		fstp qword ptr [eax]
	}
}

float vec3_cos(const vec3_t &a, const vec3_t &b)
{
	float len = (float)sqrt(vec3_dot(a, a) * vec3_dot(b, b));
	float c = vec3_dot(a, b);
	if (fabs(len) < 0.001f)
		return 1.0f;
	c = c / len;
	if (fabs(c) > 1)
		c = (float)_copysign(1.0, c);
	return c;
}

float vec3_cos_rgh(const vec3_t &a, const vec3_t &b)
{
	float len = sqrt_rgh(vec3_dot(a, a) * vec3_dot(b, b));
	float c = vec3_dot(a, b);
	if (fabs(len) < 0.001f)
		return 1.0f;
	c = c / len;
	if (fabs(c) > 1)
		c = (float)_copysign(1.0, c);
	return c;
}

float vec3_angle(const vec3_t &a, const vec3_t &b)
{
	return (float)acos(vec3_cos(a, b));
}

void vector_positive(vec3_t *v)
{
	(*v)[0] = max_f(0, (*v)[0]);
	(*v)[1] = max_f(0, (*v)[1]);
	(*v)[2] = max_f(0, (*v)[2]);
}

void cartes_2_ypr(vec3_t *out, const vec3_t &in)
{
	vec3_t v, r;
	v = in;
	float len = sqrt_acc(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
	if (len != 0.0f) {
		if (fabs(v[2]) < 0.001f) {
			if (v[0] < 0.0f)
				r[1] = 90.0f;
			else if (v[0] > 0.0f)
				r[1] = 270.0f;
			else
				r[1] = 0.0f;
		} else {
			r[1] = (float)RAD2DEG(atan(v[0] / v[2]));
			if (v[2] < 0.0f)
				r[1] += 180.0;
			r[1] = 360.0f - r[1];
		}
		r[0] = (float)RAD2DEG(asin(clamp_f(v[1] / len, -1.0f, 1.0f)));
		r[2] = 0.0f;
	} else {
		r[1] = r[0] = r[2] = 0.0f;
	}
	*out = r;
}

void ypr_2_cartes(vec3_t *out, const vec3_t &in)
{
	vec3_t a;
	a = in;
	float c = (float)cos(DEG2RAD(a[0]));
	(*out)[0] = -t_sin_d(a[1]) * c;
	(*out)[1] = t_sin_d(a[0]);
	(*out)[2] = t_cos_d(a[1]) * c;
	out->normalize();
}

bool construct_equation(const vec3_t &p, const vec3_t &n, vec4_t *out)
{
	if (n.length_squared() == 0.0f)
		return false;
	out->set(n[0], n[1], n[2], vec3_dot(p, n));
	return true;
}

bool points_compute_equation(const vec3_t &a, const vec3_t &b, const vec3_t &c, vec4_t *out, float eps)
{
	return compute_equation(a, b - a, c - a, out, eps);
}

void points_compute_normal(const vec3_t &a, const vec3_t &b, const vec3_t &c, vec4_t *out)
{
	vec3_t d1, d2;
	d1.subm(a, b);
	d2.subm(a, c);
	out->cross_product(d1, d2);
	(*out)[3] = vec3_dot(*out, a);
}

bool compute_equation(const vec3_t &p, const vec3_t &a, const vec3_t &b, vec4_t *out, float eps)
{
	out->cross_product(a, b);
	float len = out->length();
	if (len < eps)
		return false;
	out->div(len);
	(*out)[3] = vec3_dot(*out, p);
	return true;
}

void get_plane_equation(const vec3_t &a, const vec3_t &b, const vec3_t &p, vec4_t *out)
{
	vec3_t d;
	d.subm(b, a);
	*out = d;
	(*out)[3] = vec3_dot((vec3_t &)out, p);  // sic: reads the argument slots instead of the plane
}

void get_plane_normal_point(const vec3_t &p, const vec4_t &plane, vec3_t *out, float *dist)
{
	vec3_t e;
	e.addm(p, plane);
	compute_edge_plane_intersection(p, e, plane, out, 0.01f);
	if (dist)
		*dist = vec3_dist(p, *out);
}

void get_plane_normal_point(const vec3_t &p, const vec4_t &plane, const vec3_t &box, vec3_t *out, float *dist)
{
	vec3_t e;
	e.addm(p, plane);
	compute_edge_plane_intersection(p, e, plane, out, box, 0.0001f);
	if (dist)
		*dist = vec3_dist(p, *out);
}

float get_plane_dist(const vec3_t &p, const vec4_t &plane)
{
	vec3_t q;
	get_plane_normal_point(p, plane, &q, 0);
	return vec3_dist(p, q);
}

void get_edge_point(const vec3_t &a, const vec3_t &b, const vec3_t &p, vec3_t *out)
{
	vec3_t d;
	d.subm(b, a);
	d.normalize();
	out->scaled_addm(a, d, vec3_dot(d, p) - vec3_dot(d, a));
}

float get_edge_squaredist(const vec3_t &a, const vec3_t &b, const vec3_t &p)
{
	vec3_t d, e;
	d.subm(b, a);
	e.subm(p, a);
	float t = vec3_dot(e, d);
	t = t / vec3_dot(d, d) * t;
	t = t - vec3_dot(e, e);
	return -t;
}

float get_edge_dist(const vec3_t &a, const vec3_t &b, const vec3_t &p)
{
	return sqrt_acc(get_edge_squaredist(a, b, p));
}

float get_line_point_squaredist(const vec3_t &a, const vec3_t &b, const vec3_t &p, vec3_t *out)
{
	get_edge_point(a, b, p, out);
	return vec3_dist_squared(p, *out);
}

float project_point_on_line(const vec3_t &a, const vec3_t &b, const vec3_t &p, vec3_t *out)
{
	vec3_t d = b - a;
	vec3_t e = p - a;
	float len = vec3_dot(d, d);
	float t = vec3_dot(e, d) / len;
	out->scaled_addm(a, d, t);
	return t;
}

float point_line_distance_squared(const vec3_t &a, const vec3_t &b, const vec3_t &p)
{
	vec3_t q;
	project_point_on_line(a, b, p, &q);
	return vec3_dist_squared(p, q);
}

float point_line_distance_squared(const vec3_t &a, const vec3_t &b, const vec3_t &p, vec3_t *out)
{
	vec3_t q;
	project_point_on_line(a, b, p, &q);
	*out = q;
	return vec3_dist_squared(p, q);
}

float point_line_distance(const vec3_t &a, const vec3_t &b, const vec3_t &p)
{
	return sqrt_acc(point_line_distance_squared(a, b, p));
}

float point_line_distance(const vec3_t &a, const vec3_t &b, const vec3_t &p, vec3_t *out)
{
	vec3_t q;
	float d = sqrt_acc(point_line_distance_squared(a, b, p, &q));
	*out = q;
	return d;
}

float point_segment_distance_squared(const vec3_t &a, const vec3_t &b, const vec3_t &p)
{
	vec3_t q;
	float t = project_point_on_line(a, b, p, &q);
	if (t < 0.0f)
		return vec3_dist_squared(p, a);
	if (t > 1.0f)
		return vec3_dist_squared(p, b);
	return vec3_dist_squared(p, q);
}

float point_segment_distance_squared(const vec3_t &a, const vec3_t &b, const vec3_t &p, vec3_t *out)
{
	vec3_t q;
	float t = project_point_on_line(a, b, p, &q);
	*out = q;
	if (t < 0.0f)
		return vec3_dist_squared(p, a);
	if (t > 1.0f)
		return vec3_dist_squared(p, b);
	return vec3_dist_squared(p, q);
}

float point_segment_distance(const vec3_t &a, const vec3_t &b, const vec3_t &p)
{
	return sqrt_acc(point_segment_distance_squared(a, b, p));
}

float point_segment_distance(const vec3_t &a, const vec3_t &b, const vec3_t &p, vec3_t *out)
{
	vec3_t q;
	float d = sqrt_acc(point_segment_distance_squared(a, b, p, &q));
	*out = q;
	return sqrt_acc(d);  // sic: second square root
}

int compute_edge_plane_intersection(const vec3_t &a, const vec3_t &b, const vec4_t &plane, vec3_t *out, float eps)
{
	vec3_t d;
	float t, c;
	d.subm(b, a);
	if (d.length_squared() < 1e-08) {
		*out = a;
		return 1;
	}
	c = vec3_dot(d, plane);
	if (fabs(c) > eps)
		t = (plane[3] - vec3_dot(plane, a)) / c;
	else
		return 0;
	out->scaled_addm(a, d, t);
	return t >= 0.0 ? 1 : -1;
}

bool compute_limited_plane_intersection(const vec3_t &a, const vec3_t &b, const vec4_t &plane, vec3_t *out, float eps)
{
	vec3_t d;
	double t, c;
	d.subm(b, a);
	double len, dist;
	if ((len = vec3_length_squared(d)) < 1e-06) {
		*out = b;
		return false;
	}
	c = vec3_dot(d, plane);
	if (fabs(c) > 0.0001)
		t = (plane[3] - vec3_dot(plane, a)) / c;
	else {
		*out = b;
		return false;
	}
	out->scaled_addm(a, d, (float)t);
	dist = sqrt_acc((float)len);
	t *= dist;
	if (t < -eps || t > dist + eps)
		return false;
	return true;
}

float compute_edge_intersection_coef(const vec3_t &a, const vec3_t &b, const vec4_t &plane, float)
{
	vec3_t d;
	float t, c;
	d.subm(b, a);
	c = vec3_dot(d, plane);
	if (fabs(c) > 1e-06)
		t = (plane[3] - vec3_dot(plane, a)) / c;
	else
		return 0.0f;
	return t;
}

bool compute_limited_plane_intersection(const vec3_t &a, const vec3_t &b, const vec4_t &plane, vec3_t *out, const vec3_t &box, float eps)
{
	vec3_t d;
	float t, c;
	d.subm(b, a);
	c = vec3_dot(d, plane);
	if (fabs(c) > 1e-06)
		t = (plane[3] + vec3_dot_abs(plane, box) - vec3_dot(plane, a)) / c;
	else
		return false;
	out->scaled_addm(a, d, t);
	float len = d.length_squared();
	t = t * t * len;
	if (t < -(eps * eps) || t > (len + eps) * (len + eps))
		return false;
	return true;
}

void compute_limited_plane_intersection_c(const vec3_t &a, const vec3_t &b, const vec4_t &plane, vec3_t *out, const vec3_t &box, float)
{
	vec3_t d;
	float t, c;
	d.subm(b, a);
	c = vec3_dot(plane, d);
	if (fabs(c) > 1e-06)
		t = (plane[3] + vec3_dot_abs(plane, box) - vec3_dot(plane, a)) / c;
	else
		return;
	out->scaled_addm(a, d, t);
}

bool compute_edge_plane_intersection(const vec3_t &a, const vec3_t &b, const vec4_t &plane, vec3_t *out, const vec3_t &box, float eps)
{
	vec4_t p;
	p = plane;
	p[3] += vec3_dot_abs(box, plane);
	return compute_edge_plane_intersection(a, b, p, out, eps) > 0 ? true : false;
}

float get_2d_dist(const vec3_t &a, const vec3_t &b)
{
	float d = sqrt_acc((b[0] - a[0]) * (b[0] - a[0]) + (b[1] - a[1]) * (b[1] - a[1]));
	return d;
}

bool planes_identical(const vec4_t &a, const vec4_t &b, float eps)
{
	vec3_t p, q;
	if (vec3_dot(a, b) >= 1.0f - eps) {
		plane_point(&p, a);
		plane_point(&q, b);
		float d = vec3_dist_squared(p, q);
		if (d <= eps * eps && vec3_dot(a, b) > 0.0)
			return true;
	}
	return false;
}

bool planes_touch(const vec4_t &a, const vec4_t &b, float eps)
{
	vec3_t p, q;
	if (fabs(vec3_dot(a, b)) >= 1.0f - eps) {
		plane_point(&p, a);
		plane_point(&q, b);
		float d = vec3_dist_squared(p, q);
		if (d <= eps * eps)
			return true;
	}
	return false;
}

// Determinant of columns i, j, k of the three plane equations.
#define DET3(i, j, k) (a[i] * b[j] * c[k] + a[j] * b[k] * c[i] + a[k] * b[i] * c[j]) \
	- (a[k] * b[j] * c[i] + a[j] * b[i] * c[k] + a[i] * b[k] * c[j])

bool plane_intersection(const vec4_t &pa, const vec4_t &pb, const vec4_t &pc, vec3_t *out, float eps)
{
	vec4_t a, b, c;
	float d, dx, dy, dz, x, y, z;
	a = pa;
	b = pb;
	c = pc;
	reorder_equations(&a, &b, &c);
	d = DET3(0, 1, 2);
	if (fabs(d) < eps)
		return false;
	dx = DET3(3, 1, 2);
	dy = DET3(0, 3, 2);
	dz = DET3(0, 1, 3);
	x = dx / d;
	y = dy / d;
	z = dz / d;
	if (fabs(floor(x + 0.5f) - x) < 0.01f)
		x = (float)floor(x * 100.0f + 0.5f) / 100.0f;
	if (fabs(floor(y + 0.5f) - y) < 0.01f)
		y = (float)floor(y * 100.0f + 0.5f) / 100.0f;
	if (fabs(floor(z + 0.5f) - z) < 0.01f)
		z = (float)floor(z * 100.0f + 0.5f) / 100.0f;
	out->set(x, y, z);
	return true;
}

bool point_on_plane(const vec3_t &p, const vec4_t &plane, float eps)
{
	if (fabs(vec3_dot(plane, p) - plane[3]) < eps)
		return true;
	return false;
}

bool point_on_plane(const vec3_t &p, const vec4_t &plane, const vec3_t &box, float eps)
{
	vec4_t inv;
	inv = plane;
	vec4_negate(&inv);
	if (point_left(p, plane, box, eps) && point_left(p, inv, box, eps))
		return true;
	return false;
}

bool point_left(const vec3_t &p, const vec4_t &plane, float eps)
{
	if (vec3_dot(p, plane) - plane[3] - eps <= 0.0f)
		return true;
	return false;
}

bool point_left(const vec3_t &p, const vec4_t &plane)
{
	if (vec3_dot(p, plane) - plane[3] <= 0.0f)
		return true;
	return false;
}

bool point_right(const vec3_t &p, const vec4_t &plane, float eps)
{
	if (vec3_dot(p, plane) - plane[3] + eps >= 0.0f)
		return true;
	return false;
}

bool point_right(const vec3_t &p, const vec4_t &plane)
{
	if (vec3_dot(p, plane) - plane[3] >= 0.0f)
		return true;
	return false;
}

bool point_right_inv(const vec3_t &p, const vec4_t &plane, const vec3_t &box, float eps)
{
	if (vec3_dot(p, plane) - plane[3] + vec3_dot_abs(box, plane) + eps >= 0.0f)
		return true;
	return false;
}

bool point_left(const vec3_t &p, const vec4_t &plane, const vec3_t &box, float eps)
{
	if (vec3_dot(p, plane) - plane[3] - vec3_dot_abs(box, plane) - eps <= 0.0f)
		return true;
	return false;
}

bool point_left(const vec3_t &p, const vec4_t &plane, const vec3_t &box)
{
	if (vec3_dot(p, plane) - plane[3] - vec3_dot_abs(box, plane) <= 0.0f)
		return true;
	return false;
}

bool point_left_inv(const vec3_t &p, const vec4_t &plane, const vec3_t &box, float eps)
{
	if (vec3_dot(p, plane) - plane[3] + vec3_dot_abs(box, plane) - eps <= 0.0f)
		return true;
	return false;
}

bool point_left_inv(const vec3_t &p, const vec4_t &plane, float size, float eps)
{
	if (vec3_dot(p, plane) - plane[3] + vec3_dot_abs(plane, size) - eps <= 0.0f)
		return true;
	return false;
}

bool point_right(const vec3_t &p, const vec4_t &plane, const vec3_t &box, float eps)
{
	if (vec3_dot(p, plane) - plane[3] - vec3_dot_abs(box, plane) + eps >= 0.0f)
		return true;
	return false;
}

bool point_right(const vec3_t &p, const vec4_t &plane, const vec3_t &box)
{
	if (vec3_dot(p, plane) - plane[3] - vec3_dot_abs(box, plane) >= 0.0f)
		return true;
	return false;
}

int point_side(const vec3_t &p, const vec4_t &plane, float eps)
{
	float d = vec3_dot(p, plane) - plane[3];
	if (fabs(d) <= eps)
		return 0;
	if (d > 0.0f)
		return 1;
	return -1;
}

int point_side(const vec3_t &p, const vec4_t &plane)
{
	float d = vec3_dot(p, plane) - plane[3];
	if (fabs(d) == 0)
		return 0;
	return d > 0.0f ? 1 : -1;
}

int point_side(const vec3_t &p, const vec4_t &plane, const vec3_t &box, float eps)
{
	float d = vec3_dot(p, plane) - plane[3] - vec3_dot_abs(box, plane);
	if (fabs(d) <= eps)
		return 0;
	if (d >= 0.0f)
		return 1;
	return -1;
}

int point_side(const vec3_t &p, const vec4_t &plane, const vec3_t &box)
{
	float d = vec3_dot(p, plane) - plane[3] - vec3_dot_abs(box, plane);
	if (d == 0.0f)
		return 0;
	if (d >= 0.0f)
		return 1;
	return -1;
}

// 0: not on the line, 1: on the ray before a, 2: between a and b, 3: on the ray after b.
int point_on_line_2d(const float &ax, const float &ay, const float &bx, const float &by, const float &px, const float &py)
{
	if (fabs((by - ay) * (px - ax) - (py - ay) * (bx - ax)) >= max_d(fabs(bx - ax), fabs(by - ay)))
		return 0;
	if ((bx < ax && ax < px) || (by < ay && ay < py))
		return 1;
	if ((px < ax && ax < bx) || (py < ay && ay < by))
		return 1;
	if ((ax < bx && bx < px) || (ay < by && by < py))
		return 3;
	if ((px < bx && bx < ax) || (py < by && by < ay))
		return 3;
	return 2;
}

int point_on_line_xz(const vec3_t &a, const vec3_t &b, const vec3_t &p)
{
	return point_on_line_2d(a[0], a[2], b[0], b[2], p[0], p[2]);
}

int point_on_line_xy(const vec3_t &a, const vec3_t &b, const vec3_t &p)
{
	return point_on_line_2d(a[0], a[1], b[0], b[1], p[0], p[1]);
}

int point_on_line_zy(const vec3_t &a, const vec3_t &b, const vec3_t &p)
{
	return point_on_line_2d(a[1], a[2], b[1], b[2], p[1], p[2]);
}

bool points_in_line(const vec3_t &a, const vec3_t &b, const vec3_t &c)
{
	double x2 = c[0] - b[0];
	double y2 = c[1] - b[1];
	double z2 = c[2] - b[2];
	double x1 = a[0] - b[0];
	double y1 = a[1] - b[1];
	double z1 = a[2] - b[2];
	if (fabs(y1 * x2 - x1 * y2) < 0.05 && fabs(z1 * x2 - x1 * z2) < 0.05 && fabs(y1 * z2 - z1 * y2) < 0.05)
		return true;
	return false;
}

static int compare_planes(const vec4_t &a, const vec4_t &b)
{
	if (a[0] < b[0])
		return -1;
	if (a[0] > b[0])
		return 1;
	if (a[1] < b[1])
		return -1;
	if (a[1] > b[1])
		return 1;
	if (a[2] < b[2])
		return -1;
	if (a[2] > b[2])
		return 1;
	if (a[3] < b[3])
		return -1;
	if (a[3] > b[3])
		return 1;
	return 0;
}

void reorder_equations(vec4_t *a, vec4_t *b, vec4_t *c)
{
	if (compare_planes(*a, *b))
		swap_planes(a, b);
	if (compare_planes(*b, *c))
		swap_planes(b, c);
	if (compare_planes(*a, *b))
		swap_planes(a, b);
}

bool valid_point(const vec3_t &p, float limit)
{
	if (fabs(p[0]) <= limit && fabs(p[1]) <= limit && fabs(p[2]) <= limit)
		return true;
	return false;
}

float vec4_angle(const vec3_t &a, const vec3_t &b)
{
	float c;
	float la = a.length();
	float lb = b.length();
	float d = vec3_dot(a, b);
	if (la * lb == 0.0f)
		return 0.0f;
	c = d / (la * lb);
	if (c > 1.0f)
		return 0.0f;
	if (c < -1.0f)
		return 3.141592741f;
	return (float)acos(c);
}

double cos_2_sin(double x)
{
	return sqrt_acc((float)max_d(0, 1 - x * x));
}

double sin_2_cos(double x)
{
	return sqrt_acc((float)max_d(0, 1 - x * x));
}

void swap_planes(vec4_t *a, vec4_t *b)
{
	vec4_t t;
	t = *a;
	*a = *b;
	*b = t;
}

void cartes_2_spheric(vec3_t *out, const vec3_t &in)
{
	vec3_t r, v;
	v = in;
	r[2] = sqrt_acc(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
	if (r[2] > 0.0f)
		r[0] = (float)acos(v[0] / r[2]);
	else
		r[0] = 0.0f;
	if (v[0] > 0.0f)
		r[1] = (float)atan(v[1] / v[0]);
	else
		r[1] = (float)(v[1] < 0.0f ? -1 : 1);
	*out = r;
}

void spheric_2_cartes(vec3_t *out, const vec3_t &in)
{
	vec3_t a, r;
	a = in;
	r[0] = (float)(a[2] * cos(a[1]) * sin(a[0]));
	r[1] = (float)(a[2] * sin(a[1]) * sin(a[0]));
	r[2] = (float)(a[2] * cos(a[0]));
	r.normalize();
	*out = r;
}

float determine_angle(float s, float c)
{
	s = min_f(1.0f, s);
	s = max_f(-1.0f, s);
	c = min_f(1.0f, c);
	c = max_f(-1.0f, c);
	if (s >= 0.0f) {
		if (c >= 0.0f)
			return (float)RAD2DEG(asin(s));
		return (float)RAD2DEG(acos(c));
	}
	if (c < 0.0f)
		return (float)-RAD2DEG(acos(c));
	return (float)RAD2DEG(asin(s));
}

void transform_plane(vec4_t *out, const vec4_t &in, const matrix_t &m)
{
	vec3_t p;
	plane_point(&p, in);
	mult_point_matrixf(&p, &p, &m, 1, sizeof(vec3_t), sizeof(vec3_t));
	mult_vector_matrix(out, &in, &m, 1, sizeof(vec3_t), sizeof(vec3_t));
	(*out)[3] = vec3_dot(*out, p);
}

void transform_plane(vec4_t *plane, const matrix_t &m)
{
	vec3_t p;
	plane_point(&p, *plane);
	mult_point_matrixf(&p, &p, &m, 1, sizeof(vec3_t), sizeof(vec3_t));
	mult_vector_matrix(plane, plane, &m, 1, sizeof(vec3_t), sizeof(vec3_t));
	(*plane)[3] = vec3_dot(*plane, p);
}

void translate_plane(vec4_t *out, const vec4_t &in, const vec3_t &v)
{
	*out = in;
	(*out)[3] += vec3_dot(in, v);
}

void translate_plane(vec4_t *plane, const vec3_t &v)
{
	(*plane)[3] += vec3_dot(*plane, v);
}

// Cramer's rule: columns a, b, c, right side d. z may be null.
bool solve_formulas(const vec3_t &a, const vec3_t &b, const vec3_t &c, const vec3_t &d, float *x, float *y, float *z)
{
	float det = a[0] * b[1] * c[2] + a[1] * b[2] * c[0] + a[2] * b[0] * c[1] - a[0] * b[2] * c[1] - a[1] * b[0] * c[2] - a[2] * b[1] * c[0];
	if (det == 0.0f) {
		*x = *y = 0.0f;
		if (z)
			*z = 0.0f;
		return false;
	}
	float inv = 1.0f / det;
	float t = d[0] * b[1] * c[2] + d[1] * b[2] * c[0] + d[2] * b[0] * c[1] - d[0] * b[2] * c[1] - d[1] * b[0] * c[2] - d[2] * b[1] * c[0];
	if (t == 0.0f)
		*x = 0.0f;
	else
		*x = t * inv;
	t = a[0] * d[1] * c[2] + a[1] * d[2] * c[0] + a[2] * d[0] * c[1] - a[0] * d[2] * c[1] - a[1] * d[0] * c[2] - a[2] * d[1] * c[0];
	if (t == 0.0f)
		*y = 0.0f;
	else
		*y = t * inv;
	if (z) {
		t = a[0] * b[1] * d[2] + a[1] * b[2] * d[0] + a[2] * b[0] * d[1] - a[0] * b[2] * d[1] - a[1] * b[0] * d[2] - a[2] * b[1] * d[0];
		if (t == 0.0f)
			*z = 0.0f;
		else
			*z = t * inv;
	}
	return true;
}

int bit_count(unsigned int n)
{
	int count;
	for (count = 0; n; count++, n &= n - 1)
		;
	return count;
}

int bit_size(unsigned int n)
{
	int bits;
	if (n == 1)
		bits = 0;
	else
		bits = highest_bit(n - 1) + 1;
	return bits;
}

void plane_point(vec3_t *p, const vec4_t &plane)
{
	float f = 1.0f / vec3_dot(plane, plane);
	(*p)[0] = plane[0] * plane[3] * f;
	(*p)[1] = plane[1] * plane[3] * f;
	(*p)[2] = plane[2] * plane[3] * f;
}

bool compare_vpoint(const vec3_t &a, const vec3_t &b)
{
	if (fabs(a[0] - b[0]) < 0.01f && fabs(a[1] - b[1]) < 0.01f && fabs(a[2] - b[2]) < 0.01f)
		return true;
	return false;
}

bool compare_vpoint(const vec3_t &a, const vec3_t &b, float eps)
{
	if (fabs(a[0] - b[0]) < eps && fabs(a[1] - b[1]) < eps && fabs(a[2] - b[2]) < eps)
		return true;
	return false;
}

bool planes_reversed_identical(const vec4_t &a, const vec4_t &b, float eps)
{
	vec3_t p, q;
	plane_point(&p, a);
	plane_point(&q, b);
	float d = vec3_dist(p, q);
	if (vec3_dot(a, b) + 1.0f < eps && d < eps)
		return true;
	return false;
}

bool get_axis_aligned(const vec3_t &v, vec3_t *out, float eps)
{
	vec3_t t;
	t = v;
	t[0] = (float)fabs(t[0]);
	t[1] = (float)fabs(t[1]);
	t[2] = (float)fabs(t[2]);
	if ((t[0] < eps && t[1] < eps && t[2] > eps) || (t[0] < eps && t[1] > eps && t[2] < eps) || (t[0] > eps && t[1] < eps && t[2] < eps)) {
		if (out) {
			*out = v;
			if (fabs((*out)[0]) > eps) {
				if ((*out)[0] >= 0.0f)
					(*out)[0] = 1.0f;
				else
					(*out)[0] = -1.0f;
			} else
				(*out)[0] = 0.0f;
			if (fabs((*out)[1]) > eps) {
				if ((*out)[1] >= 0.0f)
					(*out)[1] = 1.0f;
				else
					(*out)[1] = -1.0f;
			} else
				(*out)[1] = 0.0f;
			if (fabs((*out)[2]) > eps) {
				if ((*out)[2] >= 0.0f)
					(*out)[2] = 1.0f;
				else
					(*out)[2] = -1.0f;
			} else
				(*out)[2] = 0.0f;
		}
		return true;
	}
	return false;
}

void project_vector2vector(const vec3_t &a, const vec3_t &b, vec3_t *out)
{
	*out = a;
	out->normalize();
	out->mul(vec3_dot(*out, b));
}

void project_vector(const vec3_t &n, const vec3_t &v, vec3_t *out)
{
	if (vec3_length_squared(v) == 0.0f) {
		*out = v;
	} else {
		vec3_t t;
		t.cross_product(n, v);
		out->cross_product(t, n);
		out->normalize();
		out->mul(vec3_dot(*out, v));
	}
}

static inline bool inside_triangle(const vec3_t &a, const vec3_t &b, const vec3_t &c, const vec3_t &p, const vec4_t &plane)
{
	int i = 0, j = 1;
	float x = (float)fabs(plane[0]);
	float y = (float)fabs(plane[1]);
	float z = (float)fabs(plane[2]);
	if (x >= y && x >= z) {
		i = 1;
		j = 2;
	} else if (y >= x && y >= z) {
		i = 0;
		j = 2;
	}
	int neg = 0, pos = 0;
	float ea, eb, ec, d;
	ea = b[j] - a[j];
	eb = -(b[i] - a[i]);
	ec = -(ea * b[i] + eb * b[j]);
	d = ea * p[i] + eb * p[j] + ec;
	if (d <= 0.0f)
		neg++;
	if (d >= 0.0f)
		pos++;
	ea = c[j] - b[j];
	eb = -(c[i] - b[i]);
	ec = -(ea * c[i] + eb * c[j]);
	d = ea * p[i] + eb * p[j] + ec;
	if (d <= 0.0f)
		neg++;
	if (d >= 0.0f)
		pos++;
	ea = a[j] - c[j];
	eb = -(a[i] - c[i]);
	ec = -(ea * a[i] + eb * a[j]);
	d = ea * p[i] + eb * p[j] + ec;
	if (d <= 0.0f)
		neg++;
	if (d >= 0.0f)
		pos++;
	if (neg == 3 || pos == 3)
		return true;
	return false;
}

bool triangle_interval_intersection(const vec3_t &a, const vec3_t &b, const vec3_t &c, const vec3_t &from, const vec3_t &to, vec3_t *out)
{
	vec4_t plane;
	points_compute_equation(a, b, c, &plane, 0.01f);
	if (compute_limited_plane_intersection(from, to, plane, out, 0.01f) == true) {
		if (to.dist_squared(*out) < 1.0)
			return false;
		return inside_triangle(a, b, c, *out, plane);
	}
	return false;
}

bool triangle_interval_intersection(const vec3_t &a, const vec3_t &b, const vec3_t &c, const vec4_t &plane, const vec3_t &from, const vec3_t &to, vec3_t *out)
{
	if (compute_limited_plane_intersection(from, to, plane, out, 0.01f) == true) {
		if (to.dist_squared(*out) < 1.0)
			return false;
		return inside_triangle(a, b, c, *out, plane);
	}
	return false;
}

bool compute_triangle_intersection(const vec3_t &a, const vec3_t &b, const vec3_t &c, const vec3_t &from, const vec3_t &to, vec3_t *out)
{
	vec4_t plane;
	points_compute_equation(a, b, c, &plane, 0.01f);
	if (compute_edge_plane_intersection(from, to, plane, out, 0.01f) == 1)
		return inside_triangle(a, b, c, *out, plane);
	return false;
}

float round(float x, int digits)
{
	float f;
	f = (float)pow(10.0, digits);
	x *= f;
	x = (float)(int)x;
	f = (float)pow(10.0, -digits);
	x *= f;
	return x;
}

bool min_max_separated(const vec3_t &min1, const vec3_t &max1, const vec3_t &min2, const vec3_t &max2)
{
	if (min1[0] > max2[0] || max1[0] < min2[0] || min1[2] > max2[2] || max1[2] < min2[2] || min1[1] > max2[1] || max1[1] < min2[1])
		return true;
	return false;
}

bool point_inside_triangle(const vec3_t &p, const vec3_t &a, const vec3_t &b, const vec3_t &c, int i, int j)
{
	float s, t;
	float px = p[i] - a[i];
	float py = p[j] - a[j];
	float bx = b[i] - a[i];
	float by = b[j] - a[j];
	float cx = c[i] - a[i];
	float cy = c[j] - a[j];
	if (bx == 0.0f) {
		if (cx == 0.0f)
			return false;
		if (by == 0.0f)
			return false;
		s = px / cx;
		if (s < 0.0f || s > 1.0f)
			return false;
		t = (py - cy * s) / by;
		if (t < 0.0f)
			return false;
	} else {
		float det = cy * bx - cx * by;
		if (det == 0.0f)
			return false;
		s = (py * bx - px * by) / det;
		if (s < 0.0f || s > 1.0f)
			return false;
		t = (px - cx * s) / bx;
		if (t < 0.0f)
			return false;
	}
	if (s + t > 1.0f)
		return false;
	return true;
}

void axis_importance(const vec3_t &v, int *first, int *second, int *third)
{
	float x = (float)fabs(v[0]);
	float y = (float)fabs(v[1]);
	float z = (float)fabs(v[2]);
	if (x >= y && x >= z) {
		*first = 0;
		if (y >= z) {
			*second = 1;
			*third = 2;
		} else {
			*second = 2;
			*third = 1;
		}
	} else if (y >= x && y >= z) {
		*first = 1;
		if (x >= z) {
			*second = 0;
			*third = 2;
		} else {
			*second = 2;
			*third = 0;
		}
	} else if (z >= x && z >= y) {
		*first = 2;
		if (x >= y) {
			*second = 0;
			*third = 1;
		} else {
			*second = 1;
			*third = 0;
		}
	}
}

void axis_importance(const vec4_t &plane, int *first, int *second, int *third)
{
	vec3_t v;
	v[0] = plane[0];
	v[1] = plane[1];
	v[2] = plane[2];
	axis_importance(v, first, second, third);
}

// Triangle/triangle overlap after Tomas Moeller, "A Fast Triangle-Triangle Intersection Test" (1997); the statement order
// follows the published macros.
#define EDGE_EDGE_TEST(v0, u0, u1) \
	bx = u0[i0] - u1[i0]; \
	by = u0[i1] - u1[i1]; \
	cx = v0[i0] - u0[i0]; \
	cy = v0[i1] - u0[i1]; \
	f = ay * bx - ax * by; \
	d = by * cx - bx * cy; \
	if ((f > 0 && d >= 0 && d <= f) || (f < 0 && d <= 0 && d >= f)) { \
		e = ax * cy - ay * cx; \
		if (f > 0) { \
			if (e >= 0 && e <= f) \
				return true; \
		} else { \
			if (e <= 0 && e >= f) \
				return true; \
		} \
	}

#define EDGE_AGAINST_TRI_EDGES(v0, v1, u0, u1, u2) { \
	float ax, ay, bx, by, cx, cy, e, d, f; \
	ax = v1[i0] - v0[i0]; \
	ay = v1[i1] - v0[i1]; \
	EDGE_EDGE_TEST(v0, u0, u1); \
	EDGE_EDGE_TEST(v0, u1, u2); \
	EDGE_EDGE_TEST(v0, u2, u0); \
}

#define POINT_IN_TRI(v0, u0, u1, u2) { \
	float a, b, c, d0, d1, d2; \
	a = u1[i1] - u0[i1]; \
	b = -(u1[i0] - u0[i0]); \
	c = -a * u0[i0] - b * u0[i1]; \
	d0 = a * v0[i0] + b * v0[i1] + c; \
	a = u2[i1] - u1[i1]; \
	b = -(u2[i0] - u1[i0]); \
	c = -a * u1[i0] - b * u1[i1]; \
	d1 = a * v0[i0] + b * v0[i1] + c; \
	a = u0[i1] - u2[i1]; \
	b = -(u0[i0] - u2[i0]); \
	c = -a * u2[i0] - b * u2[i1]; \
	d2 = a * v0[i0] + b * v0[i1] + c; \
	if (d0 * d1 > 0.0) { \
		if (d0 * d2 > 0.0) \
			return true; \
	} \
}

static bool coplanar_tri_tri(const vec3_t &n, const vec3_t &v0, const vec3_t &v1, const vec3_t &v2, const vec3_t &u0, const vec3_t &u1, const vec3_t &u2)
{
	float a[3];
	short i0, i1;
	a[0] = (float)fabs(n[0]);
	a[1] = (float)fabs(n[1]);
	a[2] = (float)fabs(n[2]);
	if (a[0] > a[1]) {
		if (a[0] > a[2]) {
			i0 = 1;
			i1 = 2;
		} else {
			i0 = 0;
			i1 = 1;
		}
	} else {
		if (a[2] > a[1]) {
			i0 = 0;
			i1 = 1;
		} else {
			i0 = 0;
			i1 = 2;
		}
	}
	EDGE_AGAINST_TRI_EDGES(v0, v1, u0, u1, u2);
	EDGE_AGAINST_TRI_EDGES(v1, v2, u0, u1, u2);
	EDGE_AGAINST_TRI_EDGES(v2, v0, u0, u1, u2);
	POINT_IN_TRI(v0, u0, u1, u2);
	POINT_IN_TRI(u0, v0, v1, v2);
	return false;
}

#define ISECT(vv0, vv1, vv2, d0, d1, d2, isect0, isect1) \
	isect0 = vv0 + (vv1 - vv0) * d0 / (d0 - d1); \
	isect1 = vv0 + (vv2 - vv0) * d0 / (d0 - d2);

#define COMPUTE_INTERVALS(vv0, vv1, vv2, d0, d1, d2, d0d1, d0d2, isect0, isect1) \
	if (d0d1 > 0.0f) { \
		ISECT(vv2, vv0, vv1, d2, d0, d1, isect0, isect1) \
	} else if (d0d2 > 0.0f) { \
		ISECT(vv1, vv0, vv2, d1, d0, d2, isect0, isect1) \
	} else if (d1 * d2 > 0.0f || d0 != 0.0f) { \
		ISECT(vv0, vv1, vv2, d0, d1, d2, isect0, isect1) \
	} else if (d1 != 0.0f) { \
		ISECT(vv1, vv0, vv2, d1, d0, d2, isect0, isect1) \
	} else if (d2 != 0.0f) { \
		ISECT(vv2, vv0, vv1, d2, d0, d1, isect0, isect1) \
	} else { \
		return coplanar_tri_tri(n1, v0, v1, v2, u0, u1, u2); \
	}

#define SORT(a, b) \
	if (a > b) { \
		float c; \
		c = a; \
		a = b; \
		b = c; \
	}

bool triangle_triangle_intersection(const vec3_t &v0, const vec3_t &v1, const vec3_t &v2, const vec3_t &u0, const vec3_t &u1, const vec3_t &u2)
{
	vec3_t e1, e2, n1, n2, dd;
	float d1, d2;
	float du0, du1, du2, dv0, dv1, dv2;
	float isect1[2], isect2[2];
	float du0du1, du0du2, dv0dv1, dv0dv2;
	short index;
	float vp0, vp1, vp2, up0, up1, up2;
	float b, c, max;

	vec3_sub(&e1, v1, v0);
	vec3_sub(&e2, v2, v0);
	vec3_cross(&n1, e1, e2);
	d1 = -vec3_dot(n1, v0);
	du0 = vec3_dot(n1, u0) + d1;
	du1 = vec3_dot(n1, u1) + d1;
	du2 = vec3_dot(n1, u2) + d1;
	if (fabs(du0) < 1e-06)
		du0 = 0.0f;
	if (fabs(du1) < 1e-06)
		du1 = 0.0f;
	if (fabs(du2) < 1e-06)
		du2 = 0.0f;
	du0du1 = du0 * du1;
	du0du2 = du0 * du2;
	if (du0du1 > 0.0f && du0du2 > 0.0f)
		return false;

	vec3_sub(&e1, u1, u0);
	vec3_sub(&e2, u2, u0);
	vec3_cross(&n2, e1, e2);
	d2 = -vec3_dot(n2, u0);
	dv0 = vec3_dot(n2, v0) + d2;
	dv1 = vec3_dot(n2, v1) + d2;
	dv2 = vec3_dot(n2, v2) + d2;
	if (fabs(dv0) < 1e-06)
		dv0 = 0.0f;
	if (fabs(dv1) < 1e-06)
		dv1 = 0.0f;
	if (fabs(dv2) < 1e-06)
		dv2 = 0.0f;
	dv0dv1 = dv0 * dv1;
	dv0dv2 = dv0 * dv2;
	if (dv0dv1 > 0.0f && dv0dv2 > 0.0f)
		return false;

	vec3_cross(&dd, n1, n2);
	max = (float)fabs(dd[0]);
	index = 0;
	b = (float)fabs(dd[1]);
	c = (float)fabs(dd[2]);
	if (b > max) {
		max = b;
		index = 1;
	}
	if (c > max) {
		max = c;
		index = 2;
	}
	vp0 = v0[index];
	vp1 = v1[index];
	vp2 = v2[index];
	up0 = u0[index];
	up1 = u1[index];
	up2 = u2[index];
	COMPUTE_INTERVALS(vp0, vp1, vp2, dv0, dv1, dv2, dv0dv1, dv0dv2, isect1[0], isect1[1]);
	COMPUTE_INTERVALS(up0, up1, up2, du0, du1, du2, du0du1, du0du2, isect2[0], isect2[1]);
	SORT(isect1[0], isect1[1]);
	SORT(isect2[0], isect2[1]);
	if (isect1[1] < isect2[0] || isect2[1] < isect1[0])
		return false;
	return true;
}
