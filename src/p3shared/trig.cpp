#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"
#include <string.h>

P3_API void v_memset32(void *, int, int);

// Default (portable) targets of the scalar function pointers, installed by p3d_init_cpu_trampoline; names as in matrix.cpp.

// The default routines need no tables.
bool default_trig_init_tables() { return true; }

float default_sin_r(float a) { return (float)sin(a); }
float default_cos_r(float a) { return (float)cos(a); }

void default_sincos_r(float a, float *s, float *c)
{
	double ds, dc;
	sincos(a, &ds, &dc);
	*s = (float)ds;
	*c = (float)dc;
}

float default_sin_d(float a) { return (float)sin(DEG2RAD(a)); }
float default_cos_d(float a) { return (float)cos(DEG2RAD(a)); }

void default_sincos_d(float a, float *s, float *c)
{
	double ds, dc;
	sincos(DEG2RAD(a), &ds, &dc);
	*s = (float)ds;
	*c = (float)dc;
}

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
