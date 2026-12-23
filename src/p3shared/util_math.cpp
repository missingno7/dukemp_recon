// Scalar and memory routines (0x26e90-0x26eff). A source file of its own: its pointers (.bss 0xbd25c-0xbd27b) stand behind all those of trig.cpp, and in
// one file the hash of the names would mix the two. File name: ours.
#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"
#include <string.h>

// The routines that p3d_init_cpu_trampoline chooses. Exported names.
extern "C" {
P3_API float (*sqrt_acc)(float);
P3_API float (*sqrt_rgh)(float);
P3_API float (*div_acc)(float, float);
P3_API float (*div_rgh)(float, float);
P3_API float (*recip_acc)(float);
P3_API float (*recip_rgh)(float);
P3_API void (__fastcall *memcpy32b)(void *, const void *, int);
P3_API void (__fastcall *memset32b)(void *, int, int);
}

P3_API void v_memset32(void *, int, int);

// Default (portable) targets of the scalar function pointers, installed by p3d_init_cpu_trampoline; names as in matrix.cpp.

void __fastcall default_memset32b(void *p, int count, int value) { v_memset32(p, value, count); }
void __fastcall default_memcpy32b(void *to, const void *from, int count) { memcpy(to, from, count * 4); }
float default_div_acc(float a, float b) { return a / b; }
float default_div_rgh(float a, float b) { return a / b; }
float default_recip_acc(float a) { return 1.0f / a; }
float default_recip_rgh(float a) { return 1.0f / a; }
float default_sqrt_acc(float a) { return (float)sqrt(a); }
float default_sqrt_rgh(float a) { return (float)sqrt(a); }

void build_fast_sqrt()
{
}
