// A second distance of two points beside vec3_t::dist(), and its square: every square is in parentheses. The scheduler of Visual C++ sees the
// difference: 0x81610 and 0xb8470 match only with this form, and 0xb8470 has dist() next to it. Names and place are ours.
#ifndef GAME_POINT_DIST_H
#define GAME_POINT_DIST_H

#include "p3/p3_math.h"

static __inline float point_dist(const vec3_t &a, const vec3_t &b)
{
	float l = ((a[0] - b[0]) * (a[0] - b[0])) + ((a[1] - b[1]) * (a[1] - b[1])) + ((a[2] - b[2]) * (a[2] - b[2]));
	return (float)sqrt(l);
}

// The same without the root, the sum returned directly: 0x4c3f0, 0xa990.
static __inline float point_dist_squared(const vec3_t &a, const vec3_t &b)
{
	return ((a[0] - b[0]) * (a[0] - b[0])) + ((a[1] - b[1]) * (a[1] - b[1])) + ((a[2] - b[2]) * (a[2] - b[2]));
}

#endif
