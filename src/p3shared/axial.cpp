#define P3_API __declspec(dllexport)
#define P3_PROVIDER
#include "p3/p3_math.h"
#include <string.h>

axial_t::axial_t()
{
	unify();
}

void axial_t::unify()
{
	unit_matrix(&matrix);
	unit_matrix(&inverse);
}

void axial_t::set(const vec3_t &x, const vec3_t &y, const vec3_t &z)
{
	unify();
	matrix[0] = x[0];
	matrix[4] = x[1];
	matrix[8] = x[2];
	matrix[1] = y[0];
	matrix[5] = y[1];
	matrix[9] = y[2];
	matrix[2] = z[0];
	matrix[6] = z[1];
	matrix[10] = z[2];
	memcpy(&inverse, &matrix, sizeof(matrix_t));
	transpose_matrix(&inverse);
}

void axial_t::rotate(const vec3_t &v)
{
	matrix_t m, inv;
	create_rotation_matrix(&m, &inv, v);
	mult_matrix_matrix_ro(&matrix, m, matrix);
	mult_matrix_matrix_lo(&inverse, inverse, inv);
}

void axial_t::translate(const vec3_t &v)
{
	matrix_t m, inv;
	create_translation_matrix(&m, &inv, v);
	mult_matrix_matrix_ro(&matrix, m, matrix);
	mult_matrix_matrix_lo(&inverse, inverse, inv);
}

void axial_t::neg_translate(const vec3_t &v)
{
	matrix_t m, inv;
	create_translation_matrix(&m, &inv, v);
	mult_matrix_matrix_ro(&matrix, inv, matrix);
	mult_matrix_matrix_lo(&inverse, inverse, m);
}

void axial_t::scale(const vec3_t &v)
{
	matrix_t m, inv;
	create_scale_matrix(&m, &inv, v);
	mult_matrix_matrix_ro(&matrix, m, matrix);
	mult_matrix_matrix_lo(&inverse, inverse, inv);
}

void axial_t::set_y(const vec3_t &v)
{
	vec3_t a, b, d, cross;
	vec3_t axes[3];
	axes[0].set(1.0f, 0.0f, 0.0f);
	axes[1].set(0.0f, 1.0f, 0.0f);
	axes[2].set(0.0f, 0.0f, 1.0f);
	if (fabs(v[0]) > fabs(v[1]) && fabs(v[0]) > fabs(v[2])) {
		if (fabs(v[1]) > fabs(v[2])) {
			a.cross_product(v, axes[2]);
			b.cross_product(v, a);
		} else {
			a.cross_product(v, axes[1]);
			b.cross_product(v, a);
		}
	} else if (fabs(v[1]) > fabs(v[0]) && fabs(v[1]) > fabs(v[2])) {
		if (fabs(v[0]) > fabs(v[2])) {
			a.cross_product(v, axes[2]);
			b.cross_product(v, a);
		} else {
			a.cross_product(v, axes[0]);
			b.cross_product(v, a);
		}
	} else if (fabs(v[0]) > fabs(v[1])) {
		a.cross_product(v, axes[1]);
		b.cross_product(v, a);
	} else {
		a.cross_product(v, axes[0]);
		b.cross_product(v, a);
	}
	a.cross_product(a, b);  // sic: set_x and set_z store this in cross, here cross stays uninitialised
	if (vec3_cos(cross, v) > 0.0f)
		b.mul(-1.0f);
	d = v;
	a.normalize();
	b.normalize();
	d.normalize();
	set(b, d, a);
	inverse = matrix;
	transpose_matrix(&matrix);
	transpose_matrix(&inverse);
}

void axial_t::set_x(const vec3_t &v)
{
	vec3_t a, b, d, cross;
	vec3_t axes[3];
	axes[0].set(1.0f, 0.0f, 0.0f);
	axes[1].set(0.0f, 1.0f, 0.0f);
	axes[2].set(0.0f, 0.0f, 1.0f);
	if (fabs(v[0]) > fabs(v[1]) && fabs(v[0]) > fabs(v[2])) {
		if (fabs(v[1]) > fabs(v[2])) {
			a.cross_product(v, axes[2]);
			b.cross_product(v, a);
		} else {
			a.cross_product(v, axes[1]);
			b.cross_product(v, a);
		}
	} else if (fabs(v[1]) > fabs(v[0]) && fabs(v[1]) > fabs(v[2])) {
		if (fabs(v[0]) > fabs(v[2])) {
			a.cross_product(v, axes[2]);
			b.cross_product(v, a);
		} else {
			a.cross_product(v, axes[0]);
			b.cross_product(v, a);
		}
	} else if (fabs(v[0]) > fabs(v[1])) {
		a.cross_product(v, axes[1]);
		b.cross_product(v, a);
	} else {
		a.cross_product(v, axes[0]);
		b.cross_product(v, a);
	}
	cross.cross_product(a, b);
	if (vec3_cos(cross, v) > 0.0f)
		b.mul(-1.0f);
	d = v;
	a.normalize();
	b.normalize();
	d.normalize();
	set(d, a, b);
	inverse = matrix;
	transpose_matrix(&matrix);
	transpose_matrix(&inverse);
}

void axial_t::set_z(const vec3_t &v)
{
	vec3_t a, b, d, cross;
	vec3_t axes[3];
	axes[0].set(1.0f, 0.0f, 0.0f);
	axes[1].set(0.0f, 1.0f, 0.0f);
	axes[2].set(0.0f, 0.0f, 1.0f);
	if (fabs(v[0]) > fabs(v[1]) && fabs(v[0]) > fabs(v[2])) {
		if (fabs(v[1]) > fabs(v[2])) {
			a.cross_product(v, axes[2]);
			b.cross_product(v, a);
		} else {
			a.cross_product(v, axes[1]);
			b.cross_product(v, a);
		}
	} else if (fabs(v[1]) > fabs(v[0]) && fabs(v[1]) > fabs(v[2])) {
		if (fabs(v[0]) > fabs(v[2])) {
			a.cross_product(v, axes[2]);
			b.cross_product(v, a);
		} else {
			a.cross_product(v, axes[0]);
			b.cross_product(v, a);
		}
	} else if (fabs(v[0]) > fabs(v[1])) {
		a.cross_product(v, axes[1]);
		b.cross_product(v, a);
	} else {
		a.cross_product(v, axes[0]);
		b.cross_product(v, a);
	}
	cross.cross_product(a, b);
	if (vec3_cos(cross, v) > 0.0f)
		b.mul(-1.0f);
	d = v;
	a.normalize();
	b.normalize();
	d.normalize();
	set(a, b, d);
	inverse = matrix;
	transpose_matrix(&matrix);
	transpose_matrix(&inverse);
}

void axial_t::mult(matrix_t *m, matrix_t *inv)
{
	mult_matrix_matrix_ro(&matrix, *m, matrix);
	mult_matrix_matrix_lo(&inverse, inverse, *inv);
}

void axial_t::mult_i(matrix_t *m, matrix_t *inv)
{
	mult_matrix_matrix_lo(&matrix, matrix, *m);
	mult_matrix_matrix_ro(&inverse, *inv, inverse);
}

void axial_t::qrotate(const vec4_t &)
{
}
