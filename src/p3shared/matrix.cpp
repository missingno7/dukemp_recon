#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"
#include <string.h>

// The routines that p3d_init_cpu_trampoline chooses. Exported names; their .bss block (0x4b930) belongs to this file.
extern "C" {
P3_API void (__fastcall *unit_matrix)(matrix_t *);
P3_API void (__fastcall *transpose_matrix)(matrix_t *);
P3_API void (__fastcall *rotate_matrix)(matrix_t *, const vec3_t &);
P3_API void (__fastcall *translate_matrix)(matrix_t *, const vec3_t &);
P3_API void (__fastcall *scale_matrix)(matrix_t *, const vec3_t &);
P3_API void (__fastcall *mult_matrix_matrix_no)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API void (__fastcall *mult_matrix_matrix_lo)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API void (__fastcall *mult_matrix_matrix_ro)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API void (__fastcall *mult_point_matrix)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API void (__fastcall *mult_point_matrixf)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API void (__fastcall *mult_vector_matrix)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API void (__fastcall *mult_vector_matrixf)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API void (__fastcall *mult_sparse_matrix_matrix_no)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API void (__fastcall *mult_point_matrix_z)(float *, const vec3_t *, const matrix_t *, int, int, int);
P3_API bool (__fastcall *matrix_get_inverse)(matrix_t *, const matrix_t &);
}

void matrix_t::unify()
{
	unit_matrix(this);
}

void matrix_t::transpose()
{
	transpose_matrix(this);
}

matrix_t matrix_t::operator*(const matrix_t &m)
{
	matrix_t r;
	mult_matrix_matrix_no(&r, *this, m);
	return r;
}

matrix_t &matrix_t::operator*=(const matrix_t &m)
{
	mult_matrix_matrix_lo(this, *this, m);
	return *this;
}

void matrix_t::rtranslate(const vec3_t &v)
{
	matrix_t m;
	translate_matrix(&m, v);
	mult_matrix_matrix_lo(this, *this, m);
}

void matrix_t::rscale(const vec3_t &v)
{
	matrix_t m;
	scale_matrix(&m, v);
	mult_matrix_matrix_lo(this, *this, m);
}

void matrix_t::translate(const vec3_t &v)
{
	matrix_t m;
	translate_matrix(&m, v);
	mult_left(m);
}

void matrix_t::scale(const vec3_t &v)
{
	matrix_t m;
	scale_matrix(&m, v);
	mult_left(m);
}

void matrix_t::rotate(const vec3_t &v)
{
	matrix_t m;
	rotate_matrix(&m, v);
	mult_left(m);
}

void matrix_t::inv_rotate(const vec3_t &v)
{
	matrix_t m;
	rotate_matrix(&m, -v);
	mult_left(m);
}

void matrix_t::inv_translate(const vec3_t &v)
{
	matrix_t m;
	m.unify();
	m.data[12] = -v[0];
	m.data[13] = -v[1];
	m.data[14] = -v[2];
	mult_left(m);
}

void matrix_t::inv_scale(const vec3_t &v)
{
	matrix_t m;
	m.unify();
	m.data[0] = 1.0f / v[0];
	m.data[5] = 1.0f / v[1];
	m.data[10] = 1.0f / v[2];
	mult_left(m);
}

void __fastcall create_rotation_matrix(matrix_t *m, matrix_t *inv, const vec3_t &v)
{
	rotate_matrix(m, v);
	if (inv) {
		*inv = *m;
		inv->transpose();
	}
}

void __fastcall matrix_rotate(matrix_t *m, const vec3_t &v)
{
	matrix_t r;
	rotate_matrix(&r, v);
	mult_matrix_matrix_lo(m, *m, r);
}

void __fastcall create_translation_matrix(matrix_t *m, matrix_t *inv, const vec3_t &v)
{
	if (m)
		translate_matrix(m, v);
	if (inv)
		translate_matrix(inv, -v);
}

void __fastcall matrix_translate(matrix_t *m, const vec3_t &v)
{
	matrix_t r;
	translate_matrix(&r, v);
	mult_matrix_matrix_lo(m, *m, r);
}

void __fastcall create_scale_matrix(matrix_t *m, matrix_t *inv, const vec3_t &v)
{
	if (m)
		scale_matrix(m, v);
	if (inv) {
		unit_matrix(inv);
		inv->data[0] = 1.0f / v[0];
		inv->data[5] = 1.0f / v[1];
		inv->data[10] = 1.0f / v[2];
	}
}

void __fastcall matrix_scale(matrix_t *m, const vec3_t &v)
{
	matrix_t r;
	scale_matrix(&r, v);
	mult_matrix_matrix_lo(m, *m, r);
}

void __fastcall mult_matrix_matrix(matrix_t *r, const matrix_t &a, const matrix_t &b)
{
	matrix_t m;
	mult_matrix_matrix_no(&m, a, b);
	*r = m;
}

// b is a 3x3 matrix, extended with the row and column 0 0 0 1.
void __fastcall mult_matrix_matrix_3x3(matrix_t *r, const matrix_t &a, const float *b)
{
	static float last[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float row[4];
	for (int i = 0; i < 4; i++) {
		int j;
		for (j = 0; j < 3; j++)
			row[j] = a(i, 0) * b[j] + a(i, 1) * b[3 + j] + a(i, 2) * b[6 + j] + a(i, 3) * last[j];
		row[3] = a(i, 0) * last[3] + a(i, 1) * last[3] + a(i, 2) * last[3] + a(i, 3) * last[3];
		for (j = 0; j < 4; j++)
			(*r)(i, j) = row[j];
	}
}

void __fastcall mult_zero_matrix(vec3_t *r, const matrix_t &m)
{
	r->set(m.data[12], m.data[13], m.data[14]);
	if (m.data[15] != 1.0f && m.data[15] != 0.0f)
		r->div(m.data[15]);
}

void __fastcall mult_weighted_parray(vec3_t *out, const vec3_t *in, const float *weight, const unsigned char *index, const matrix_t *m, unsigned int weights, unsigned int count)
{
	vec3_t *end = out + count;
	for (; out < end; out++, in++) {
		out->reset();
		const float *wend = weight + weights;
		for (; weight < wend; weight++, index++) {
			if (*index == 0 && *weight == 0.0f)
				continue;
			vec3_t v;
			mult_point_matrixf(&v, in, m + *index, 1, sizeof(vec3_t), sizeof(vec3_t));
			out->scaled_add(v, *weight);
		}
	}
}

void __fastcall mult_weighted_varray(vec3_t *out, const vec3_t *in, const float *weight, const unsigned char *index, const matrix_t *m, unsigned int weights, unsigned int count)
{
	vec3_t *end = out + count;
	for (; out < end; out++, in++) {
		out->reset();
		const float *wend = weight + weights;
		for (; weight < wend; weight++, index++) {
			if (*index == 0 && *weight == 0.0f)
				continue;
			vec3_t v;
			mult_vector_matrixf(&v, in, m + *index, 1, sizeof(vec3_t), sizeof(vec3_t));
			out->scaled_add(v, *weight);
		}
	}
}

// Default (portable) targets of the matrix function pointers, installed by p3d_init_cpu_trampoline. The names follow the
// exported default_rgb_stream_* functions installed next to them; the originals are not known.

void __fastcall default_unit_matrix(matrix_t *m)
{
	memset(m, 0, sizeof(matrix_t));
	m->data[0] = 1.0f;
	m->data[5] = 1.0f;
	m->data[10] = 1.0f;
	m->data[15] = 1.0f;
}

void __fastcall default_translate_matrix(matrix_t *m, const vec3_t &v)
{
	unit_matrix(m);
	m->data[12] = v[0];
	m->data[13] = v[1];
	m->data[14] = v[2];
}

void __fastcall default_scale_matrix(matrix_t *m, const vec3_t &v)
{
	unit_matrix(m);
	m->data[0] = v[0];
	m->data[5] = v[1];
	m->data[10] = v[2];
}

void __fastcall default_rotate_matrix(matrix_t *m, const vec3_t &v)
{
	matrix_t x, y, z, t;
	unit_matrix(&x);
	unit_matrix(&y);
	unit_matrix(&z);
	x.data[5] = t_cos_d(v[0]);
	x.data[6] = t_sin_d(-v[0]);
	x.data[9] = t_sin_d(v[0]);
	x.data[10] = t_cos_d(v[0]);
	y.data[0] = t_cos_d(v[1]);
	y.data[2] = t_sin_d(v[1]);
	y.data[8] = t_sin_d(-v[1]);
	y.data[10] = t_cos_d(v[1]);
	z.data[0] = t_cos_d(v[2]);
	z.data[1] = t_sin_d(-v[2]);
	z.data[4] = t_sin_d(v[2]);
	z.data[5] = t_cos_d(v[2]);
	mult_sparse_matrix_matrix_no(&t, x, y);
	mult_sparse_matrix_matrix_no(m, z, t);
}

void __fastcall default_mult_vector_matrix(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size)
{
	while (count) {
		vec3_t v = *in;
		for (int i = 0; i < 3; i++) {
			(*out)[i] = 0.0f;
			for (int j = 0; j < 3; j++)
				(*out)[i] += v[j] * (*m)(j, i);
		}
		out = (vec3_t *)((char *)out + out_size);
		in = (const vec3_t *)((const char *)in + in_size);
		count--;
	}
}

void __fastcall default_mult_vector_matrixf(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size)
{
	while (count) {
		vec3_t v = *in;
		for (int i = 0; i < 3; i++) {
			(*out)[i] = 0.0f;
			for (int j = 0; j < 3; j++)
				(*out)[i] += v[j] * (*m)(j, i);
		}
		out = (vec3_t *)((char *)out + out_size);
		in = (const vec3_t *)((const char *)in + in_size);
		count--;
	}
}

void __fastcall default_mult_point_matrix(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size)
{
	while (count) {
		vec3_t v = *in;
		float w = 0.0f;
		int j;
		for (int i = 0; i < 3; i++) {
			(*out)[i] = 0.0f;
			for (j = 0; j < 3; j++)
				(*out)[i] += v[j] * (*m)(j, i);
			(*out)[i] += (*m)(3, i);
		}
		for (j = 0; j < 3; j++)
			w += v[j] * (*m)(j, 3);
		w += (*m)(3, 3);
		if (w != 1.0f)
			*out /= w;
		out = (vec3_t *)((char *)out + out_size);
		in = (const vec3_t *)((const char *)in + in_size);
		count--;
	}
}

void __fastcall default_mult_point_matrixf(vec3_t *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size)
{
	while (count) {
		vec3_t v = *in;
		for (int i = 0; i < 3; i++) {
			(*out)[i] = 0.0f;
			for (int j = 0; j < 3; j++)
				(*out)[i] += v[j] * (*m)(j, i);
			(*out)[i] += (*m)(3, i);
		}
		out = (vec3_t *)((char *)out + out_size);
		in = (const vec3_t *)((const char *)in + in_size);
		count--;
	}
}

void __fastcall default_mult_point_matrix_z(float *out, const vec3_t *in, const matrix_t *m, int count, int out_size, int in_size)
{
	while (count) {
		const float *v = in->dp();
		*out = v[0] * m->data[2] + v[1] * m->data[6] + v[2] * m->data[10] + m->data[14];
		in = (const vec3_t *)((const char *)in + in_size);
		out = (float *)((char *)out + out_size);
		count--;
	}
}

void __fastcall default_mult_matrix_matrix_lo(matrix_t *r, const matrix_t &a, const matrix_t &b)
{
	float row[4];
	for (int i = 0; i < 4; i++) {
		int j;
		for (j = 0; j < 4; j++)
			row[j] = a(i, 0) * b(0, j) + a(i, 1) * b(1, j) + a(i, 2) * b(2, j) + a(i, 3) * b(3, j);
		for (j = 0; j < 4; j++)
			(*r)(i, j) = row[j];
	}
}

void __fastcall default_mult_matrix_matrix_ro(matrix_t *r, const matrix_t &a, const matrix_t &b)
{
	float col[4];
	for (int j = 0; j < 4; j++) {
		int i;
		for (i = 0; i < 4; i++)
			col[i] = a(i, 0) * b(0, j) + a(i, 1) * b(1, j) + a(i, 2) * b(2, j) + a(i, 3) * b(3, j);
		for (i = 0; i < 4; i++)
			(*r)(i, j) = col[i];
	}
}

void __fastcall default_mult_matrix_matrix_no(matrix_t *r, const matrix_t &a, const matrix_t &b)
{
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
			(*r)(i, j) = a(i, 0) * b(0, j) + a(i, 1) * b(1, j) + a(i, 2) * b(2, j) + a(i, 3) * b(3, j);
}

// For matrices whose last column is 0, 0, 0, 1.
void __fastcall default_mult_sparse_matrix_matrix_no(matrix_t *r, const matrix_t &a, const matrix_t &b)
{
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			(*r)(i, j) = a(i, 0) * b(0, j) + a(i, 1) * b(1, j) + a(i, 2) * b(2, j);
	(*r)(0, 3) = 0.0f;
	(*r)(1, 3) = 0.0f;
	(*r)(2, 3) = 0.0f;
	(*r)(3, 0) = a(3, 0) * b(0, 0) + a(3, 1) * b(1, 0) + a(3, 2) * b(2, 0) + b(3, 0);
	(*r)(3, 1) = a(3, 0) * b(0, 1) + a(3, 1) * b(1, 1) + a(3, 2) * b(2, 1) + b(3, 1);
	(*r)(3, 2) = a(3, 0) * b(0, 2) + a(3, 1) * b(1, 2) + a(3, 2) * b(2, 2) + b(3, 2);
	(*r)(3, 3) = 1.0f;
}

void __fastcall default_transpose_matrix(matrix_t *m)
{
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < i; j++) {
			float t = (*m)(j, i);
			(*m)(j, i) = (*m)(i, j);
			(*m)(i, j) = t;
		}
	}
}

// Inverse from the 2x2 minors of the last two and the first two columns.
bool __fastcall default_matrix_get_inverse(matrix_t *out, const matrix_t &in)
{
	float t[12];
	t[0] = in.data[10] * in.data[15] - in.data[14] * in.data[11];
	t[1] = in.data[6] * in.data[15] - in.data[14] * in.data[7];
	t[2] = in.data[6] * in.data[11] - in.data[10] * in.data[7];
	t[3] = in.data[2] * in.data[15] - in.data[14] * in.data[3];
	t[4] = in.data[2] * in.data[11] - in.data[10] * in.data[3];
	t[5] = in.data[2] * in.data[7] - in.data[6] * in.data[3];
	t[6] = in.data[8] * in.data[13] - in.data[12] * in.data[9];
	t[7] = in.data[4] * in.data[13] - in.data[12] * in.data[5];
	t[8] = in.data[4] * in.data[9] - in.data[8] * in.data[5];
	t[9] = in.data[0] * in.data[13] - in.data[12] * in.data[1];
	t[10] = in.data[0] * in.data[9] - in.data[8] * in.data[1];
	t[11] = in.data[0] * in.data[5] - in.data[4] * in.data[1];
	out->data[0] = t[0] * in.data[5] - t[1] * in.data[9] + t[2] * in.data[13];
	out->data[1] = t[3] * in.data[9] - t[0] * in.data[1] - t[4] * in.data[13];
	out->data[2] = t[1] * in.data[1] - t[3] * in.data[5] + t[5] * in.data[13];
	out->data[3] = t[4] * in.data[5] - t[2] * in.data[1] - t[5] * in.data[9];
	out->data[4] = t[1] * in.data[8] - t[0] * in.data[4] - t[2] * in.data[12];
	out->data[5] = t[0] * in.data[0] - t[3] * in.data[8] + t[4] * in.data[12];
	out->data[6] = t[3] * in.data[4] - t[1] * in.data[0] - t[5] * in.data[12];
	out->data[7] = t[2] * in.data[0] - t[4] * in.data[4] + t[5] * in.data[8];
	out->data[8] = t[6] * in.data[7] - t[7] * in.data[11] + t[8] * in.data[15];
	out->data[9] = t[9] * in.data[11] - t[6] * in.data[3] - t[10] * in.data[15];
	out->data[10] = t[7] * in.data[3] - t[9] * in.data[7] + t[11] * in.data[15];
	out->data[11] = t[10] * in.data[7] - t[8] * in.data[3] - t[11] * in.data[11];
	out->data[12] = t[7] * in.data[10] - t[6] * in.data[6] - t[8] * in.data[14];
	out->data[13] = t[6] * in.data[2] - t[9] * in.data[10] + t[10] * in.data[14];
	out->data[14] = t[9] * in.data[6] - t[7] * in.data[2] - t[11] * in.data[14];
	out->data[15] = t[8] * in.data[2] - t[10] * in.data[6] + t[11] * in.data[10];
	float det = in.data[0] * out->data[0] + in.data[4] * out->data[1] + in.data[8] * out->data[2] + in.data[12] * out->data[3];
	det = 1.0f / det;
	for (int i = 0; i < 16; i++)
		out->data[i] *= det;
	return true;
}
