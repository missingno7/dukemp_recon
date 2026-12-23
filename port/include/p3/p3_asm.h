// Takes the place of src/include/p3/p3_asm.h (this folder stands first in the include path): the helpers that the original has in inline assembler, in C++.
// Same results: round to nearest even; the order of the operations of vec3_lerp is that of the assembler (which keeps 80 bits between them).
#ifndef P3_ASM_H
#define P3_ASM_H
#include "p3/p3_math.h"

// Too large, or no number: the instruction of the x86 gives 0x80000000, that of ARM something else.
inline int round_int(float value) { return value >= -2147483648.0f && value < 2147483648.0f ? (int)__builtin_rintf(value) : (int)0x80000000; }
// The result of the instruction for 0 is undefined; nobody asks for it (the operand of __builtin_clz must not be 0 either).
inline int highest_bit(unsigned int x) { return 31 - __builtin_clz(x); }
inline int lowest_bit(unsigned int x) { return __builtin_ctz(x); }
inline void vec3_lerp(vec3_t *d, const vec3_t *a, const vec3_t *b, float t)
{
	const float *p = (const float *)a, *q = (const float *)b;
	float *r = (float *)d;
	for (int i = 0; i < 3; i++)
		r[i] = (float)((double)p[i] + ((double)q[i] - p[i]) * t);
}
inline vec3_t &vec3_t::lerp(const vec3_t &a, const vec3_t &b, float t)
{
	vec3_lerp(this, &a, &b, t);
	return *this;
}
#endif
