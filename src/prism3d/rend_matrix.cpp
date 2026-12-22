// Modelview and camera matrix stacks. File name: ours.
#include "prism3d/rend.h"

static matrix_t *inverse;
static matrix_t *camera_inverse;
static matrix_t camera_inverse_stack[16];
static vec3_t camera_position;
static matrix_t camera_stack[16];
static matrix_t *camera;
static matrix_t matrix_stack[16];
static matrix_t inverse_stack[16];
static int depth;
static matrix_t *matrix;
static int camera_depth;
static bool modelview_changed;
static bool camera_changed;
static int stamp;

void rend_clear_stack()
{
	depth = 1;
	matrix = matrix_stack;
	inverse = inverse_stack;
	unit_matrix(matrix);
	unit_matrix(inverse);
	rend_modelview_changed();
	rend_frustum_changed();
}

void rend_reset_camera()
{
	camera_depth = 1;
	camera = camera_stack;
	camera_inverse = camera_inverse_stack;
	unit_matrix(camera);
	unit_matrix(camera_inverse);
}

void rend_push()
{
	matrix[1] = matrix[0];
	inverse[1] = inverse[0];
	matrix++;
	inverse++;
	depth++;
}

void rend_push_mult(const matrix_t *m, const matrix_t *i)
{
	mult_matrix_matrix_no(matrix + 1, *m, *matrix);
	mult_matrix_matrix_no(inverse + 1, *inverse, *i);
	matrix++;
	inverse++;
	depth++;
	rend_modelview_changed();
	rend_frustum_changed();
}

void rend_pop()
{
	depth--;
	matrix--;
	inverse--;
	rend_modelview_changed();
	rend_frustum_changed();
}

void rend_load(const matrix_t *m, const matrix_t *i)
{
	*matrix = *m;
	*inverse = *i;
	rend_modelview_changed();
	rend_frustum_changed();
}

void rend_mult(const matrix_t *m, const matrix_t *i)
{
	mult_matrix_matrix_ro(matrix, *m, *matrix);
	mult_matrix_matrix_lo(inverse, *inverse, *i);
	rend_modelview_changed();
	rend_frustum_changed();
}

void rend_identity()
{
	unit_matrix(matrix);
	unit_matrix(inverse);
	rend_modelview_changed();
	rend_frustum_changed();
}

void rend_scale(const vec3_t &v)
{
	matrix_t m, i;

	create_scale_matrix(&m, &i, v);
	rend_mult(&m, &i);
}

void rend_translate(const vec3_t &v)
{
	matrix_t m, i;

	create_translation_matrix(&m, &i, v);
	rend_mult(&m, &i);
}

void rend_rotate(const vec3_t &v)
{
	matrix_t m, i;

	create_rotation_matrix(&m, &i, v);
	rend_mult(&m, &i);
}

void rend_qrotate(const quat_t &q)
{
	matrix_t m, i;

	if (q[3] < 1.0f) {
		q.get_matrix(&m);
		q.get_imatrix(&i);
		rend_mult(&m, &i);
	}
}

int rend_matrix_stamp()
{
	return stamp;
}

const matrix_t *rend_get_matrix()
{
	return matrix;
}

const matrix_t *rend_get_inverse()
{
	return inverse;
}

void rend_camera_push(const matrix_t *m, const matrix_t *i)
{
	*++camera = *m;
	*++camera_inverse = *i;
	camera_depth++;
	rend_frustum_changed();
	camera_changed = true;
}

void rend_camera_view(const matrix_t *m, const matrix_t *i)
{
	*camera = *m;
	*camera_inverse = *i;
	rend_frustum_changed();
	camera_changed = true;
}

void rend_camera_pop()
{
	camera--;
	camera_inverse--;
	camera_depth--;
	rend_frustum_changed();
	camera_changed = true;
}

// Camera position in model space.
void rend_get_camera(vec3_t *out)
{
	if (camera_changed) {
		camera_position.set(0, 0, 0);
		camera_inverse->mult_point(&camera_position);
		inverse->mult_point(&camera_position);
		camera_changed = false;
	}
	*out = camera_position;
}

void rend_modelview_changed()
{
	modelview_changed = true;
	camera_changed = true;
	stamp++;
}

const matrix_t *rend_camera_matrix()
{
	return camera;
}

const matrix_t *rend_camera_inverse()
{
	return camera_inverse;
}

void rend_get_projection(matrix_t *m)
{
	renderer->projection_get(m);
}
