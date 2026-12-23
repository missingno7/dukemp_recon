// A second distance of two points beside vec3_t::dist(): every square is in parentheses and the sum goes through a variable.
// The scheduler of Visual C++ sees the difference: 0x81610 and 0xb8470 match only with this form, and 0xb8470 has dist() next to it.
// The name and the place of the function are ours.
#ifndef GAME_POINT_DIST_H
#define GAME_POINT_DIST_H

#include "p3/p3_math.h"

static __inline float point_dist(const vec3_t &a, const vec3_t &b)
{
	float l = ((a[0] - b[0]) * (a[0] - b[0])) + ((a[1] - b[1]) * (a[1] - b[1])) + ((a[2] - b[2]) * (a[2] - b[2]));
	return (float)sqrt(l);
}

#endif
