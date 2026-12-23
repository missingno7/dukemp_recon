// Product by components, declared in p3_math.h. STRONG: actor_proj_glopp_e::draw_globs (0x3fbe0) has it inlined with a result
// of its own that is copied to the argument. In its own file because the definition inside the class changes the register and
// scheduling choice of four functions that do not use it (0x6a6e0, 0x86d00, 0x8d3b0, 0xa9000).
#ifndef GAME_VEC3_MULT_H
#define GAME_VEC3_MULT_H
#include "p3/p3_math.h"

inline vec3_t vec3_t::operator*(const vec3_t &v) const
{
	vec3_t r;
	r.dp()[0] = dp()[0] * v.dp()[0];
	r.dp()[1] = dp()[1] * v.dp()[1];
	r.dp()[2] = dp()[2] * v.dp()[2];
	return r;
}

#endif
