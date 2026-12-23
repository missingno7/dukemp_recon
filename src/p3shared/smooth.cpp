// Point and direction on a cubic curve. The names of the file and of the static helpers are ours; the original stands between shader.cpp and snd_device.cpp.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"

static inline float mix(float a, float b, float s, float t)
{
	return s * a + t * b;
}

static inline void bezier_point(const vec3_t &a, const vec3_t &b, const vec3_t &c, const vec3_t &d, float t, vec3_t &out)
{
	float s = 1.0f - t;
	float s3 = s * s * s;
	float t3 = t * t * t;
	out.set(s3 * a[0] + mix(b[0], c[0], s, t) * s * t * 3.0f + t3 * d[0],
		s3 * a[1] + mix(b[1], c[1], s, t) * s * t * 3.0f + t3 * d[1],
		s3 * a[2] + mix(b[2], c[2], s, t) * s * t * 3.0f + t3 * d[2]);
}

static inline void bezier_tangent(const vec3_t &a, const vec3_t &b, const vec3_t &c, const vec3_t &d, float t, vec3_t &out)
{
	float t2 = t * t;
	float d0 = 6.0f * t - 3.0f * t2 - 3.0f;
	float d1 = t2 * 9.0f - t * 12.0f + 3.0f;
	float d2 = 6.0f * t - 9.0f * t2;
	float d3 = t2 * 3.0f;
	out.set(d[0] * d3 + b[0] * d1 + d2 * c[0] + d0 * a[0],
		d[1] * d3 + b[1] * d1 + d2 * c[1] + d0 * a[1],
		d[2] * d3 + b[2] * d1 + d2 * c[2] + d0 * a[2]);
}

void smooth_curve(const vec3_t &from, const vec3_t &start, const vec3_t &to, const vec3_t &end, float t, vec3_t *pos, vec3_t *tangent)
{
	vec3_t p0(from), p1(from + start), p2(to - end), p3(to);
	bezier_point(p0, p1, p2, p3, t, *pos);
	bezier_tangent(p0, p1, p2, p3, t, *tangent);
	tangent->normalize();
}
