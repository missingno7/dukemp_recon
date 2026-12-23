// unit: src/prism3d/rend_projection.cpp
// replaces: void rend_get_proj_matrix(matrix_t *out)
// Port: the angle is that of a screen of 4:3; others show more (port_edges). The original takes it for the longer side, which on a wide screen cuts off
// above and below. render_device_t::frustum does the same for the picture.
void rend_get_proj_matrix(matrix_t *out)
{
	float x, y;

	port_edges(&x, &y);
	float t = (float)tan(DEG2RAD(projection->fov * 0.5f));
	float *m = out->data;
	memset(m, 0, 16 * sizeof(float));
	m[0] = 1.0f / (t * x);
	m[5] = 1.0f / (t * 0.75f * y);
	m[10] = (projection->z_far + projection->z_near) / (projection->z_far - projection->z_near);
	m[11] = 1.0f;
	m[14] = -2.0f * projection->z_far * projection->z_near / (projection->z_far - projection->z_near);
}
