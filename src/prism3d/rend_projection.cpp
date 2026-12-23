// View frustum and projection stack (0x1fd10-0x20370). File name: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <math.h>
#include "prism3d/prism3d.h"
#include "prism3d/rend.h"

struct projection_t {
	float z_near;
	float z_far;
	float fov;
};

static bool dirty;
static projection_t proj_stack[8];
static projection_t *projection = proj_stack;

static vec4_t planes[7];  // 112 bytes in .bss; only six are used
static unsigned int num_planes;

// Four vectors that no code uses. PROVEN: the table of initialisers has five entries for this file whose functions do nothing (0x1fc70-0x1fd00, table
// 0x3c0bc-0x3c0cc); one is for planes, and in front of planes .bss has a hole of 48 bytes (0xa0958), room for four vec3_t. The names are ours.
static vec3_t origin;
static vec3_t forward;
static vec3_t right;
static vec3_t center;

// The six planes of the view volume, from the product of the matrices.
void update_frustum()
{
	matrix_t m, p;

	if (!dirty)
		return;
	mult_matrix_matrix_no(&m, *matrix, *rend_camera);
	rend_get_proj_matrix(&p);
	mult_matrix_matrix_lo(&m, m, p);
	planes[0][0] = m(0, 3) + m(0, 0);
	planes[0][1] = m(1, 3) + m(1, 0);
	planes[0][2] = m(2, 3) + m(2, 0);
	planes[0][3] = -(m(3, 3) + m(3, 0));
	planes[1][0] = m(0, 3) - m(0, 0);
	planes[1][1] = m(1, 3) - m(1, 0);
	planes[1][2] = m(2, 3) - m(2, 0);
	planes[1][3] = -(m(3, 3) - m(3, 0));
	planes[2][0] = m(0, 3) - m(0, 1);
	planes[2][1] = m(1, 3) - m(1, 1);
	planes[2][2] = m(2, 3) - m(2, 1);
	planes[2][3] = -(m(3, 3) - m(3, 1));
	planes[3][0] = m(0, 3) + m(0, 1);
	planes[3][1] = m(1, 3) + m(1, 1);
	planes[3][2] = m(2, 3) + m(2, 1);
	planes[3][3] = -(m(3, 3) + m(3, 1));
	planes[4][0] = m(0, 3) + m(0, 2);
	planes[4][1] = m(1, 3) + m(1, 2);
	planes[4][2] = m(2, 3) + m(2, 2);
	planes[4][3] = -(m(3, 3) + m(3, 2));
	planes[5][0] = m(0, 3) - m(0, 2);
	planes[5][1] = m(1, 3) - m(1, 2);
	planes[5][2] = m(2, 3) - m(2, 2);
	planes[5][3] = -(m(3, 3) - m(3, 2));
	for (int i = 0; i < 6; i++) {
		vec4_t *v = &planes[i];
		float len = vec3_dot(*v, *v);
		if (len != 0.0f) {
			len = 1.0f / (float)sqrt(len);
			(*v)[0] *= len;
			(*v)[1] *= len;
			(*v)[2] *= len;
			(*v)[3] *= len;
		}
	}
	num_planes = 6;
	dirty = false;
}

// box: the eight corners.

uchar_or_bool rend_sphere_visible(const vec3_t &pos, float radius)
{
	if (dirty)
		update_frustum();
	vec4_t *p = planes;
	for (int i = 0; i < num_planes; i++) {
		const vec4_t &plane = *p;
		if (plane[0] * pos[0] + plane[1] * pos[1] + plane[2] * pos[2] - plane[3] + radius <= 0.0f)
			return false;
		p++;
	}
	return true;
}

P3_EXPORT uchar_or_bool rend_box_visible(const vec3_t *box)
{
	if (dirty)
		update_frustum();
	for (unsigned int i = 0; i < num_planes; i++) {
		int outside = 0;

		for (int j = 0; j < 8; j++) {
			if (point_left(box[j], planes[i], -1.0f))
				outside++;
		}
		if (outside == 8)
			return false;
	}
	return true;
}

P3_EXPORT uchar_or_bool rend_sphere_visible_dist(const vec3_t &pos, float radius, float distance)
{
	if (dirty)
		update_frustum();
	if (planes[4][0] * pos[0] + planes[4][1] * pos[1] + planes[4][2] * pos[2] - planes[4][3] - distance > 0.0f)
		return false;
	return rend_sphere_visible(pos, radius);
}

void rend_frustum_changed()
{
	dirty = true;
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
		float t = (float)tan(DEG2RAD(projection->fov * 0.5f));
		right = projection->z_near * t;
		left = -right;
		top = right * aspect;
		bottom = -top;
	} else {
		aspect = width / height;
		float t = (float)tan(DEG2RAD(projection->fov * 0.5f));
		top = projection->z_near * t;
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
	projection = proj_stack;
	rend_projection_change(2.0f, 1000.0f, 90.0f);
}

void rend_projection_get(float *z_near, float *z_far, float *fov)
{
	*z_near = projection->z_near;
	*z_far = projection->z_far;
	*fov = projection->fov;
}
