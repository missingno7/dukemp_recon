#ifndef P3_ASM_H
#define P3_ASM_H
#include "p3/p3_math.h"

// Small helpers that the original has in inline assembler. Evidence: config/assembly.json, checked by tools/asmlist.py.
// Include this file only where they are used.

// Rounds to the nearest integer with the current rounding mode of the FPU. The name is ours.
inline int round_int(float value)
{
	__asm {
		fld value
		sub esp, 4
		fistp dword ptr [esp]
		pop eax
	}
}

// Number of the highest bit that is set. p3builder.exe has it as a separate function. The name is ours.
inline int highest_bit(unsigned int x)
{
	__asm bsr eax, x
}

// Number of the lowest bit that is set. The name is ours.
inline int lowest_bit(unsigned int x)
{
	__asm bsf eax, x
}

// d = a + (b - a) * t. p3builder.exe has it as a separate function of four arguments. The name is ours.
inline void vec3_lerp(vec3_t *d, const vec3_t *a, const vec3_t *b, float t)
{
	__asm {
		fld t
		mov eax, a
		mov ebx, b
		mov edx, d
		fld dword ptr [eax]
		fld dword ptr [ebx]
		fld st(1)
		fsubp st(1), st
		fmul st, st(2)
		faddp st(1), st
		fstp dword ptr [edx]
		fld dword ptr [eax + 4]
		fld dword ptr [ebx + 4]
		fld st(1)
		fsubp st(1), st
		fmul st, st(2)
		faddp st(1), st
		fstp dword ptr [edx + 4]
		fld dword ptr [eax + 8]
		fld dword ptr [ebx + 8]
		fld st(1)
		fsubp st(1), st
		fmulp st(2), st
		faddp st(1), st
		fstp dword ptr [edx + 8]
	}
}

inline vec3_t &vec3_t::lerp(const vec3_t &a, const vec3_t &b, float t)
{
	vec3_lerp(this, &a, &b, t);
	return *this;
}

#endif
