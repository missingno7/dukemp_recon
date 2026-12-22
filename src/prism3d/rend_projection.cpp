// Projection stack. File name: ours.
#include <math.h>
#include "prism3d/rend.h"

struct projection_t {
	float z_near;
	float z_far;
	float fov;
};

static bool frustum_changed;
static projection_t stack[8];
static projection_t *projection = stack;

void rend_frustum_changed()
{
	frustum_changed = true;
}

void rend_get_proj_matrix(matrix_t *out)
{
	rect_t w;
	float aspect, right, left, top, bottom;

	rend_get_workspace(&w);
	float width = w.r - w.l;
	float height = w.t - w.b;
	if (width > height) {
		aspect = height / width;
		float t = (float)tan(0.0174533f * (projection->fov * 0.5f));
		right = t * projection->z_near;
		left = -right;
		top = right * aspect;
		bottom = -top;
	} else {
		aspect = width / height;
		float t = (float)tan(0.0174533f * (projection->fov * 0.5f));
		top = t * projection->z_near;
		bottom = -top;
		right = top * aspect;
		left = -right;
	}
	float *m = out->data;
	m[0] = 2.0f * projection->z_near / (right - left);
	m[1] = 0;
	m[2] = 0;
	m[3] = 0;
	m[4] = 0;
	m[5] = 2.0f * projection->z_near / (top - bottom);
	m[6] = 0;
	m[7] = 0;
	m[8] = (right + left) / (right - left);
	m[9] = (top + bottom) / (top - bottom);
	m[10] = (projection->z_far + projection->z_near) / (projection->z_far - projection->z_near);
	m[11] = 1.0f;
	m[12] = 0;
	m[13] = 0;
	m[14] = -2.0f * projection->z_far * projection->z_near / (projection->z_far - projection->z_near);
	m[15] = 0;
}

void rend_projection(float z_near, float z_far, float fov)
{
	projection_t *p = ++projection;

	p->z_near = z_near;
	p->z_far = z_far;
	p->fov = fov;
	rend_projection_changed();
	rend_frustum_changed();
}

void rend_projection_change(float z_near, float z_far, float fov)
{
	projection->z_near = z_near;
	projection->z_far = z_far;
	projection->fov = fov;
	rend_projection_changed();
	rend_frustum_changed();
}

void rend_projection_pop()
{
	projection--;
	rend_projection_changed();
	rend_frustum_changed();
}

void rend_projection_clear()
{
	projection = stack;
	rend_projection_change(2.0f, 1000.0f, 90.0f);
}

void rend_projection_get(float *z_near, float *z_far, float *fov)
{
	*z_near = projection->z_near;
	*z_far = projection->z_far;
	*fov = projection->fov;
}
