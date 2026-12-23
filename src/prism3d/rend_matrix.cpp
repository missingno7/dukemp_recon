// Modelview and camera matrix stacks. File name: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "prism3d/rend.h"

matrix_t *inverse;
static matrix_t *camera_inverse;
static matrix_t camera_inv_stack[16];
static vec3_t cam_pos;
static matrix_t cam_matrix_stack[16];
matrix_t *rend_camera;
static matrix_t rend_stack[16];
static matrix_t modelview_inverse_stack[16];
static int depth = 0;
matrix_t *matrix = 0;
static int camera_depth = 0;
static bool modelview_changed = false;
static bool camera_changed = false;
int stamp = 0;

void rend_clear_stack()
{
	depth = 1;
	matrix = rend_stack;
	inverse = modelview_inverse_stack;
	unit_matrix(matrix);
	unit_matrix(inverse);
	rend_modelview_changed();
	rend_frustum_changed();
}

void rend_reset_camera()
{
	camera_depth = 1;
	rend_camera = cam_matrix_stack;
	camera_inverse = camera_inv_stack;
	unit_matrix(rend_camera);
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
	*++rend_camera = *m;
	*++camera_inverse = *i;
	camera_depth++;
	rend_frustum_changed();
	camera_changed = true;
}

void rend_camera_view(const matrix_t *m, const matrix_t *i)
{
	*rend_camera = *m;
	*camera_inverse = *i;
	rend_frustum_changed();
	camera_changed = true;
}

void rend_camera_pop()
{
	rend_camera--;
	camera_inverse--;
	camera_depth--;
	rend_frustum_changed();
	camera_changed = true;
}

// Camera position in model space.
void rend_get_camera(vec3_t *out)
{
	if (camera_changed) {
		cam_pos.set(0, 0, 0);
		camera_inverse->mult_point(&cam_pos);
		inverse->mult_point(&cam_pos);
		camera_changed = false;
	}
	*out = cam_pos;
}

void rend_modelview_changed()
{
	modelview_changed = true;
	camera_changed = true;
	stamp++;
}

const matrix_t *rend_camera_matrix()
{
	return rend_camera;
}

const matrix_t *rend_camera_inverse()
{
	return camera_inverse;
}

void rend_get_projection(matrix_t *m)
{
	renderer->projection_get(m);
}
