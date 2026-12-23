// The routines behind the vec3 function pointers (0x27480-0x2773f). A source file of its own: the pointers (.bss 0xbd2bc-0xbd2d7) stand behind all
// variables of vector.cpp (0xbd27c-0xbd2bb), and in one file the hash of the names would mix the two. File name: ours.
#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"

// The routines that p3d_init_cpu_trampoline chooses. Exported names.
extern "C" {
P3_API void (__fastcall *vec3_cross)(vec3_t *, const vec3_t &, const vec3_t &);
P3_API void (__fastcall *vec3_mag)(float *, const vec3_t &);
P3_API void (__fastcall *vec3_rotate)(vec3_t *, const vec3_t &, const vec3_t &);
P3_API void (__fastcall *vec3_mag_rgh)(float *, const vec3_t &);
P3_API int (__fastcall *vec3_cmp_mag)(const vec3_t &, const vec3_t &);
P3_API int (__fastcall *vec3_cmp)(const vec3_t &, const vec3_t &);
P3_API void (__fastcall *vec3_normalize_fast)(vec3_t *, const vec3_t &);
}

// Default (portable) targets of the vec3 function pointers, installed by p3d_init_cpu_trampoline; names as in matrix.cpp.

void __fastcall default_vec3_mag(float *r, const vec3_t &v)
{
	*r = sqrt_acc(vec3_dot(v, v));
}

void __fastcall default_vec3_mag_rgh(float *r, const vec3_t &v)
{
	*r = sqrt_rgh(vec3_dot(v, v));
}

// sic: this is b x a.
void __fastcall default_vec3_cross(vec3_t *r, const vec3_t &a, const vec3_t &b)
{
	(*r)[0] = a[2] * b[1] - a[1] * b[2];
	(*r)[1] = a[0] * b[2] - a[2] * b[0];
	(*r)[2] = a[1] * b[0] - a[0] * b[1];
}

// 0: same length, 1: a is longer, 2: b is longer.
int __fastcall default_vec3_cmp_mag(const vec3_t &a, const vec3_t &b)
{
	float la = vec3_dot(a, a);
	float lb = vec3_dot(b, b);
	if (la == lb)
		return 0;
	if (la > lb)
		return 1;
	return 2;
}

int __fastcall default_vec3_cmp(const vec3_t &a, const vec3_t &b)
{
	if (a[0] == b[0] && a[1] == b[1] && a[2] == b[2])
		return 0;
	return 1;
}

void __fastcall default_vec3_normalize_fast(vec3_t *r, const vec3_t &v)
{
	float l = sqrt_acc(vec3_dot(v, v));
	if (l != 0.0f) {
		l = recip_acc(l);
		(*r)[0] = v[0] * l;
		(*r)[1] = v[1] * l;
		(*r)[2] = v[2] * l;
	}
}

void __fastcall default_vec3_rotate(vec3_t *r, const vec3_t &v, const vec3_t &ypr)
{
	float s0 = t_sin_d(ypr[0]);
	float c0 = t_cos_d(ypr[0]);
	float s1 = t_sin_d(ypr[1]);
	float c1 = t_cos_d(ypr[1]);
	float s2 = t_sin_d(ypr[2]);
	float c2 = t_cos_d(ypr[2]);
	float x, y, z;
	*r = v;
	x = v[0];
	y = v[1];
	(*r)[1] = y * c2 - x * s2;
	(*r)[0] = x * c2 + y * s2;
	y = (*r)[1];
	z = (*r)[2];
	(*r)[2] = y * s0 - z * c0;
	(*r)[1] = y * c0 + z * s0;
	x = (*r)[0];
	z = (*r)[2];
	(*r)[2] = x * s1 - z * c1;
	(*r)[0] = z * s1 + x * c1;
}
