// Binds the fastest routines for the processor. File name and all names of file scope are ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#define P3_API __declspec(dllexport)
#include <string.h>
#include "p3/p3_cpu.h"
#include "p3/if_message.h"

// The routines that p3d_init_cpu_trampoline chooses. Exported names; their .bss block (0x4aa90) belongs to this file.
extern "C" {
P3_API const char *(*p3d_get_cpu_name)();
P3_API unsigned int (*p3d_get_cpu_speed)();
P3_API const char *(*p3d_get_cpu_vendor)();
P3_API unsigned int (*p3d_identify_cpu)();
}

// Nothing refers to it. The bytes (0x46428) stand in front of the strings of this file; not static, as the compiler would have dropped it. Name ours.
const char *cpu_unknown = "unknown";

static char cap_text[512];

// Appends a word to the list.
#define CAP(flag, text) \
	if (flags & flag) { \
		if (p != cap_text) \
			p = v_stpcat(p, " "); \
		p = v_stpcat(p, text); \
	}

const char *get_cpuflag_caps(unsigned int flags)
{
	memset(cap_text, 0, sizeof(cap_text));
	char *p = cap_text;
	CAP(CPU_FPU, "fpu")
	CAP(CPU_CMOV, "cmov")
	CAP(CPU_MMX, "mmx")
	CAP(CPU_MMXEXT, "mmxext")
	CAP(CPU_CXMMX, "cxmmx")
	CAP(CPU_3DNOW, "3dnow")
	CAP(CPU_3DNOWEXT, "3dnowext")
	CAP(CPU_SSE, "sse")
	CAP(CPU_SSE2, "sse2")
	return cap_text;
}

void p3d_init_cpu_trampoline_pre()
{
	p3d_trig_init_tables = default_trig_init_tables;
	p3d_identify_cpu = identify_cpu;
	p3d_get_cpu_speed = get_cpu_speed;
	p3d_get_cpu_name = get_cpu_name;
	p3d_get_cpu_vendor = get_cpu_vendor;
}

#define HAVE(mask) ((flags & (mask)) == (mask))

void p3d_init_cpu_trampoline(unsigned int flags, bool warn, bool force_default)
{
	message("<cpu> Setting up code base to default C++ versions");
	t_sin_r = default_sin_r;
	t_cos_r = default_cos_r;
	t_sincos_r = default_sincos_r;
	t_sin_d = default_sin_d;
	t_cos_d = default_cos_d;
	t_sincos_d = default_sincos_d;
	memset32b = default_memset32b;
	memcpy32b = default_memcpy32b;
	div_acc = default_div_acc;
	div_rgh = default_div_rgh;
	recip_acc = default_recip_acc;
	recip_rgh = default_recip_rgh;
	sqrt_acc = default_sqrt_acc;
	sqrt_rgh = default_sqrt_rgh;
	vec3_mag = default_vec3_mag;
	vec3_mag_rgh = default_vec3_mag_rgh;
	vec3_cross = default_vec3_cross;
	vec3_cmp_mag = default_vec3_cmp_mag;
	vec3_cmp = default_vec3_cmp;
	vec3_normalize_fast = default_vec3_normalize_fast;
	vec3_rotate = default_vec3_rotate;
	unit_matrix = default_unit_matrix;
	translate_matrix = default_translate_matrix;
	scale_matrix = default_scale_matrix;
	rotate_matrix = default_rotate_matrix;
	mult_point_matrix = default_mult_point_matrix;
	mult_point_matrixf = default_mult_point_matrixf;
	mult_point_matrix_z = default_mult_point_matrix_z;
	mult_vector_matrix = default_mult_vector_matrix;
	mult_vector_matrixf = default_mult_vector_matrixf;
	mult_matrix_matrix_lo = default_mult_matrix_matrix_lo;
	mult_matrix_matrix_ro = default_mult_matrix_matrix_ro;
	mult_matrix_matrix_no = default_mult_matrix_matrix_no;
	mult_sparse_matrix_matrix_no = default_mult_sparse_matrix_matrix_no;
	transpose_matrix = default_transpose_matrix;
	matrix_get_inverse = default_matrix_get_inverse;
	map_add_patch = default_map_add_patch;
	map_add_scaled_patch = default_map_add_scaled_patch;
	map_add_map_scaled_patch = default_map_add_map_scaled_patch;
	rgb_stream_add = default_rgb_stream_add;
	rgb_stream_add_noalpha = default_rgb_stream_add_noalpha;
	rgb_stream_scale = default_rgb_stream_scale;
	rgb_stream_scale_const = default_rgb_stream_scale_const;
	rgb_stream_scaled_add = default_rgb_stream_scaled_add;
	rgb_stream_scaled_add_noalpha = default_rgb_stream_scaled_add_noalpha;
	mm_memcpy = memcpy;
	if (force_default) {
		message("<cpu> Code base forced to default C++ versions.");
		return;
	}
	message("<cpu> cpu features utilized: %s", get_cpuflag_caps(flags));
	if (HAVE(CPU_MMX)) {
		map_add_patch = map_add_patch_mmx;
		map_add_scaled_patch = map_add_scaled_patch_mmx;
		map_add_map_scaled_patch = map_add_map_scaled_patch_mmx;
		rgb_stream_add = rgb_stream_add_mmx;
		rgb_stream_add_noalpha = rgb_stream_add_noalpha_mmx;
		rgb_stream_scale = rgb_stream_scale_mmx;
		rgb_stream_scale_const = rgb_stream_scale_const_mmx;
		mm_memcpy = mm_memcpy_mmx;
	}
	if (flags & (CPU_SSE | CPU_MMXEXT)) {
		map_add_map_scaled_patch = map_add_map_scaled_patch_mmxext;
		rgb_stream_scale = rgb_stream_scale_mmxext;
		rgb_stream_scale_const = rgb_stream_scale_const_mmxext;
	}
	if (!HAVE(CPU_FPU)) {
		if (warn)
			message("<cpu> Invalid cpu specified!! Trying legacy code base (this might crash).");
	}
	memset32b = memset32b_fpu;
	memcpy32b = memcpy32b_fpu;
	div_acc = div_acc_fpu;
	div_rgh = div_rgh_fpu;
	recip_acc = recip_acc_fpu;
	recip_rgh = recip_rgh_fpu;
	sqrt_acc = sqrt_acc_fpu;
	sqrt_rgh = sqrt_rgh_fpu;
	vec3_mag = vec3_mag_fpu;
	vec3_mag_rgh = vec3_mag_rgh_fpu;
	vec3_cross = vec3_cross_fpu;
	vec3_cmp_mag = vec3_cmp_mag_fpu;
	vec3_cmp = vec3_cmp_fpu;
	vec3_normalize_fast = vec3_normalize_fast_fpu;
	unit_matrix = unit_matrix_fpu;
	translate_matrix = translate_matrix_fpu;
	scale_matrix = scale_matrix_fpu;
	mult_matrix_matrix_lo = mult_matrix_matrix_lo_fpu;
	mult_matrix_matrix_ro = mult_matrix_matrix_ro_fpu;
	mult_matrix_matrix_no = mult_matrix_matrix_no_fpu;
	mult_sparse_matrix_matrix_no = mult_sparse_matrix_matrix_no_fpu;
	transpose_matrix = transpose_matrix_fpu;
	mult_point_matrix = mult_point_matrix_fpu;
	mult_point_matrixf = mult_point_matrixf_fpu;
	mult_vector_matrix = mult_vector_matrix_fpu;
	mult_vector_matrixf = mult_vector_matrix_fpu;
	if (HAVE(CPU_FPU | CPU_CMOV)) {
		vec3_cmp_mag = vec3_cmp_mag_cmov;
		vec3_cmp = vec3_cmp_cmov;
	}
	if (HAVE(CPU_FPU | CPU_MMX)) {
		memset32b = memset32b_mmx;
		memcpy32b = memcpy32b_mmx;
		unit_matrix = unit_matrix_mmx;
		translate_matrix = translate_matrix_mmx;
		scale_matrix = scale_matrix_mmx;
	}
	if (HAVE(CPU_FPU | CPU_MMX | CPU_MMXEXT)) {
		memset32b = memset32b_mmxext;
		memcpy32b = memcpy32b_mmxext;
	}
	if (HAVE(CPU_MMX | CPU_3DNOW)) {
		mm_memcpy = mm_memcpy_3dnow;
	}
	if (HAVE(CPU_MMX | CPU_MMXEXT)) {
		mm_memcpy = mm_memcpy_mmxext;
	}
	if (HAVE(CPU_FPU | CPU_MMX | CPU_3DNOW)) {
		div_acc = div_acc_3dnow;
		div_rgh = div_rgh_3dnow;
		recip_acc = recip_acc_3dnow;
		recip_rgh = recip_rgh_3dnow;
		sqrt_acc = sqrt_acc_3dnow;
		sqrt_rgh = sqrt_rgh_3dnow;
		vec3_mag = vec3_mag_3dnow;
		vec3_mag_rgh = vec3_mag_rgh_3dnow;
		vec3_cross = vec3_cross_3dnow;
		vec3_cmp_mag = vec3_cmp_mag_3dnow;
		vec3_cmp = vec3_cmp_3dnow;
		vec3_normalize_fast = vec3_normalize_fast_3dnow;
		mult_matrix_matrix_no = mult_matrix_matrix_no_3dnow;
		mult_sparse_matrix_matrix_no = mult_sparse_matrix_matrix_no_3dnow;
		mult_matrix_matrix_lo = mult_matrix_matrix_lo_3dnow;
		mult_matrix_matrix_ro = mult_matrix_matrix_ro_3dnow;
		mult_point_matrix = mult_point_matrix_3dnow;
		mult_point_matrixf = mult_point_matrixf_3dnow;
		mult_vector_matrix = mult_vector_matrix_3dnow;
		mult_vector_matrixf = mult_vector_matrix_3dnow;
		matrix_get_inverse = matrix_get_inverse_3dnow;
	}
	if (HAVE(CPU_FPU | CPU_MMX | CPU_3DNOW | CPU_3DNOWEXT)) {
		vec3_cross = vec3_cross_3dnowext;
	}
	if (HAVE(CPU_FPU | CPU_MMX | CPU_3DNOW | CPU_MMXEXT)) {
		vec3_cmp = vec3_cmp_3dnow_mmxext;
	}
	if (HAVE(CPU_FPU | CPU_MMX | CPU_3DNOW | CPU_3DNOWEXT | CPU_MMXEXT)) {
		vec3_cmp_mag = vec3_cmp_mag_3dnowext;
		matrix_get_inverse = matrix_get_inverse_3dnowext;
	}
	if (HAVE(CPU_SSE)) {
		mm_memcpy = mm_memcpy_sse;
	}
	if (HAVE(CPU_FPU | CPU_SSE)) {
		mult_matrix_matrix_no = mult_matrix_matrix_no_sse;
		mult_sparse_matrix_matrix_no = mult_sparse_matrix_matrix_no_sse;
		mult_point_matrix = mult_point_matrix_sse;
		mult_point_matrixf = mult_point_matrixf_sse;
		mult_vector_matrix = mult_vector_matrix_sse;
		mult_vector_matrixf = mult_vector_matrix_sse;
		matrix_get_inverse = matrix_get_inverse_sse;
		vec3_mag = vec3_mag_sse;
		vec3_mag_rgh = vec3_mag_rgh_sse;
		vec3_cross = vec3_cross_sse;
		vec3_cmp_mag = vec3_cmp_mag_sse;
		vec3_cmp = vec3_cmp_sse;
		vec3_normalize_fast = vec3_normalize_fast_sse;
		div_acc = div_acc_sse;
		div_rgh = div_rgh_sse;
		recip_acc = recip_acc_sse;
		recip_rgh = recip_rgh_sse;
		sqrt_acc = sqrt_acc_sse;
		sqrt_rgh = sqrt_rgh_sse;
	}
}
