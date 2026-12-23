#ifndef P3_CPU_PTR_H
#define P3_CPU_PTR_H
#include "p3_macros.h"

class vec3_t;
class matrix_t;
// CPU dispatch pointers; signatures from their call sites in p3builder.exe.
extern "C" {
P3_API extern float (*sqrt_acc)(float);
P3_API extern float (*sqrt_rgh)(float);
P3_API extern float (*t_sin_d)(float);
P3_API extern float (*t_cos_d)(float);
P3_API extern void (__fastcall *vec3_cross)(vec3_t *, const vec3_t &, const vec3_t &);  // codeview
P3_API extern void (__fastcall *vec3_mag)(float *, const vec3_t &);  // codeview
P3_API extern void (__fastcall *vec3_rotate)(vec3_t *, const vec3_t &, const vec3_t &);
P3_API extern void (__fastcall *unit_matrix)(matrix_t *);
P3_API extern void (__fastcall *transpose_matrix)(matrix_t *);
P3_API extern void (__fastcall *rotate_matrix)(matrix_t *, const vec3_t &);
P3_API extern void (__fastcall *translate_matrix)(matrix_t *, const vec3_t &);
P3_API extern void (__fastcall *scale_matrix)(matrix_t *, const vec3_t &);
P3_API extern void (__fastcall *mult_matrix_matrix_no)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API extern void (__fastcall *mult_matrix_matrix_lo)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API extern void (__fastcall *mult_matrix_matrix_ro)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API extern void (__fastcall *mult_point_matrix)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API extern void (__fastcall *mult_point_matrixf)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API extern void (__fastcall *mult_vector_matrix)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API extern void (__fastcall *mult_vector_matrixf)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
// Signatures from their default targets in p3shared (p3d_init_cpu_trampoline).
P3_API extern float (*t_sin_r)(float);
P3_API extern float (*t_cos_r)(float);
P3_API extern void (*t_sincos_d)(float, float *, float *);
P3_API extern void (*t_sincos_r)(float, float *, float *);
P3_API extern float (*div_acc)(float, float);
P3_API extern float (*div_rgh)(float, float);
P3_API extern float (*recip_acc)(float);
P3_API extern float (*recip_rgh)(float);
P3_API extern void (__fastcall *vec3_mag_rgh)(float *, const vec3_t &);
P3_API extern int (__fastcall *vec3_cmp_mag)(const vec3_t &, const vec3_t &);
P3_API extern int (__fastcall *vec3_cmp)(const vec3_t &, const vec3_t &);
P3_API extern void (__fastcall *vec3_normalize_fast)(vec3_t *, const vec3_t &);
P3_API extern void (__fastcall *mult_sparse_matrix_matrix_no)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API extern void (__fastcall *mult_point_matrix_z)(float *, const vec3_t *, const matrix_t *, int, int, int);
P3_API extern bool (__fastcall *matrix_get_inverse)(matrix_t *, const matrix_t &);
}

#endif
