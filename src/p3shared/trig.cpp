#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"

// The routines that p3d_init_cpu_trampoline chooses. Exported names; .bss 0xbd240-0xbd25b.
extern "C" {
P3_API float (*t_sin_d)(float);
P3_API float (*t_cos_d)(float);
P3_API float (*t_sin_r)(float);
P3_API float (*t_cos_r)(float);
P3_API void (*t_sincos_d)(float, float *, float *);
P3_API void (*t_sincos_r)(float, float *, float *);
P3_API bool (*p3d_trig_init_tables)();
}

// Default (portable) targets of the sine and cosine function pointers, installed by p3d_init_cpu_trampoline; names as in matrix.cpp.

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
