// vec3_t::rotatem_yaw: the methods exist (CodeView of p3builder.exe), the bodies are ours. Unlike rotate_yaw_rad both results are computed before
// the first store. Evidence: the inlined copy at duke_base 0x84c20, where v is *this.
// Not in p3_math.h, where they belong: two more inline bodies there swap two stack slots of duke_base 0x6a6e0 (a tie the compiler breaks by its symbols).
#ifndef P3_ROTATEM_H
#define P3_ROTATEM_H
#include "p3_math.h"

inline vec3_t &vec3_t::rotatem_yaw_rad(const vec3_t &v, float a)
{
	float s = t_sin_r(a);
	float c = t_cos_r(a);
	float vx = v.dp()[0], vz = v.dp()[2];
	float nx = vx * c - s * vz;
	float nz = vz * c + vx * s;
	dp()[0] = nx;
	dp()[1] = v.dp()[1];
	dp()[2] = nz;
	return *this;
}

inline vec3_t &vec3_t::rotatem_yaw(const vec3_t &v, float a) { return rotatem_yaw_rad(v, DEG2RAD(a)); }

#endif
