/* granny.dll 0x3f380-0x42710: the butterflies of the transform of fft.c. All names are ours. */

void reorder_16(float *a)
{
	float x1r, x1i, x2r, x2i, x3r, x3i, x4r, x4i, x5r, x5i, x7r, x7i, x8r, x8i, x10r, x10i, x11r, x11i, x12r, x12i, x13r, x13i, x14r, x14i;

	x1r = a[2];
	x1i = a[3];
	x2r = a[4];
	x2i = a[5];
	x3r = a[6];
	x3i = a[7];
	x4r = a[8];
	x4i = a[9];
	x5r = a[10];
	x5i = a[11];
	x7r = a[14];
	x7i = a[15];
	x8r = a[16];
	x8i = a[17];
	x10r = a[20];
	x10i = a[21];
	x11r = a[22];
	x11i = a[23];
	x12r = a[24];
	x12i = a[25];
	x13r = a[26];
	x13i = a[27];
	x14r = a[28];
	x14i = a[29];
	a[2] = x8r;
	a[3] = x8i;
	a[4] = x4r;
	a[5] = x4i;
	a[6] = x12r;
	a[7] = x12i;
	a[8] = x2r;
	a[9] = x2i;
	a[10] = x10r;
	a[11] = x10i;
	a[14] = x14r;
	a[15] = x14i;
	a[16] = x1r;
	a[17] = x1i;
	a[20] = x5r;
	a[21] = x5i;
	a[22] = x13r;
	a[23] = x13i;
	a[24] = x3r;
	a[25] = x3i;
	a[26] = x11r;
	a[27] = x11i;
	a[28] = x7r;
	a[29] = x7i;
}

void reorder_16_conjugate(float *a)
{
	float x1r, x1i, x2r, x2i, x3r, x3i, x4r, x4i, x5r, x5i, x6r, x6i, x7r, x7i, x8r, x8i, x9r, x9i, x10r, x10i, x11r, x11i, x12r, x12i, x13r, x13i, x14r, x14i, x15r, x15i;

	x1r = a[2];
	x1i = a[3];
	x2r = a[4];
	x2i = a[5];
	x3r = a[6];
	x3i = a[7];
	x4r = a[8];
	x4i = a[9];
	x5r = a[10];
	x5i = a[11];
	x6r = a[12];
	x6i = a[13];
	x7r = a[14];
	x7i = a[15];
	x8r = a[16];
	x8i = a[17];
	x9r = a[18];
	x9i = a[19];
	x10r = a[20];
	x10i = a[21];
	x11r = a[22];
	x11i = a[23];
	x12r = a[24];
	x12i = a[25];
	x13r = a[26];
	x13i = a[27];
	x14r = a[28];
	x14i = a[29];
	x15r = a[30];
	x15i = a[31];
	a[2] = x15r;
	a[3] = x15i;
	a[4] = x7r;
	a[5] = x7i;
	a[6] = x11r;
	a[7] = x11i;
	a[8] = x3r;
	a[9] = x3i;
	a[10] = x13r;
	a[11] = x13i;
	a[12] = x5r;
	a[13] = x5i;
	a[14] = x9r;
	a[15] = x9i;
	a[16] = x1r;
	a[17] = x1i;
	a[18] = x14r;
	a[19] = x14i;
	a[20] = x6r;
	a[21] = x6i;
	a[22] = x10r;
	a[23] = x10i;
	a[24] = x2r;
	a[25] = x2i;
	a[26] = x12r;
	a[27] = x12i;
	a[28] = x4r;
	a[29] = x4i;
	a[30] = x8r;
	a[31] = x8i;
}

void reorder_8(float *a)
{
	float x1r, x1i, x3r, x3i, x4r, x4i, x6r, x6i;

	x1r = a[2];
	x1i = a[3];
	x3r = a[6];
	x3i = a[7];
	x4r = a[8];
	x4i = a[9];
	x6r = a[12];
	x6i = a[13];
	a[2] = x4r;
	a[3] = x4i;
	a[6] = x6r;
	a[7] = x6i;
	a[8] = x1r;
	a[9] = x1i;
	a[12] = x3r;
	a[13] = x3i;
}

void reorder_8_conjugate(float *a)
{
	float x1r, x1i, x2r, x2i, x3r, x3i, x4r, x4i, x5r, x5i, x6r, x6i, x7r, x7i;

	x1r = a[2];
	x1i = a[3];
	x2r = a[4];
	x2i = a[5];
	x3r = a[6];
	x3i = a[7];
	x4r = a[8];
	x4i = a[9];
	x5r = a[10];
	x5i = a[11];
	x6r = a[12];
	x6i = a[13];
	x7r = a[14];
	x7i = a[15];
	a[2] = x7r;
	a[3] = x7i;
	a[4] = x3r;
	a[5] = x3i;
	a[6] = x5r;
	a[7] = x5i;
	a[8] = x1r;
	a[9] = x1i;
	a[10] = x6r;
	a[11] = x6i;
	a[12] = x2r;
	a[13] = x2i;
	a[14] = x4r;
	a[15] = x4i;
}

void butterflies(int n, float *a, float *w);                        /* 0x40f30 */
void butterflies_2(int n, float *a, float *w);                      /* 0x41340 */
void transform_leaves(int n, float *a, int nw, float *w);             /* 0x418d0 */
void transform_leaves_2(int n, float *a, int nw, float *w);           /* 0x41970 */
void transform_16(float *a, float *w);                                /* 0x41a10 */
void transform_16_2(float *a, float *w);                              /* 0x42010 */
void transform_8(float *a, float *w);                                 /* 0x42710 */
void transform_8_2(float *a, float *w);                               /* 0x42940 */
void transform_recursive(int n, float *a, int nw, float *w);
void transform_recursive_2(int n, float *a, int nw, float *w);
void transform_tree(int n, float *a, int nw, float *w);
void transform_tree_2(int n, float *a, int nw, float *w);

void transform_recursive(int n, float *a, int nw, float *w)
{
	int m;

	m = n >> 2;
	butterflies(n, a, w + (nw - 2 * m));
	if (n > 512) {
		transform_recursive(m, a, nw, w);
		transform_recursive_2(m, a + m, nw, w);
		transform_recursive(m, a + 2 * m, nw, w);
		transform_recursive(m, a + 3 * m, nw, w);
	} else {
		transform_tree(n, a, nw, w);
	}
}

void transform_recursive_2(int n, float *a, int nw, float *w)
{
	int m;

	m = n >> 2;
	butterflies_2(n, a, w + (nw - n));
	if (n > 512) {
		transform_recursive(m, a, nw, w);
		transform_recursive_2(m, a + m, nw, w);
		transform_recursive(m, a + 2 * m, nw, w);
		transform_recursive_2(m, a + 3 * m, nw, w);
	} else {
		transform_tree_2(n, a, nw, w);
	}
}

void transform_tree(int n, float *a, int nw, float *w)
{
	int j, k, m;

	for (m = n >> 2; m > 128; m >>= 2) {
		for (k = m; k < n; k <<= 2) {
			for (j = k - m; j < n; j += 4 * k) {
				butterflies(m, &a[j], &w[nw - (m >> 1)]);
				butterflies_2(m, &a[k + j], &w[nw - m]);
				butterflies(m, &a[2 * k + j], &w[nw - (m >> 1)]);
			}
		}
		butterflies(m, &a[n - m], &w[nw - (m >> 1)]);
	}
	for (k = m; k < n; k <<= 2) {
		for (j = k - m; j < n; j += 4 * k) {
			butterflies(m, &a[j], &w[nw - (m >> 1)]);
			transform_leaves(m, &a[j], nw, w);
			butterflies_2(m, &a[k + j], &w[nw - m]);
			transform_leaves_2(m, &a[k + j], nw, w);
			butterflies(m, &a[2 * k + j], &w[nw - (m >> 1)]);
			transform_leaves(m, &a[2 * k + j], nw, w);
		}
	}
	butterflies(m, &a[n - m], &w[nw - (m >> 1)]);
	transform_leaves(m, &a[n - m], nw, w);
}

void transform_tree_2(int n, float *a, int nw, float *w)
{
	int j, k, m, half;

	for (half = n >> 1, m = n >> 2; m > 128; m >>= 2) {
		for (k = m; k < half; k <<= 2) {
			for (j = k - m; j < half; j += 2 * k) {
				butterflies(m, &a[j], &w[nw - (m >> 1)]);
				butterflies(m, &a[half + j], &w[nw - (m >> 1)]);
			}
			for (j = 2 * k - m; j < half; j += 4 * k) {
				butterflies_2(m, &a[j], &w[nw - m]);
				butterflies_2(m, &a[half + j], &w[nw - m]);
			}
		}
	}
	for (k = m; k < half; k <<= 2) {
		for (j = k - m; j < half; j += 2 * k) {
			butterflies(m, &a[j], &w[nw - (m >> 1)]);
			transform_leaves(m, &a[j], nw, w);
			butterflies(m, &a[half + j], &w[nw - (m >> 1)]);
			transform_leaves(m, &a[half + j], nw, w);
		}
		for (j = 2 * k - m; j < half; j += 4 * k) {
			butterflies_2(m, &a[j], &w[nw - m]);
			transform_leaves_2(m, &a[j], nw, w);
			butterflies_2(m, &a[half + j], &w[nw - m]);
			transform_leaves_2(m, &a[half + j], nw, w);
		}
	}
}

void transform_leaves(int n, float *a, int nw, float *w)
{
	if (n == 128) {
		transform_16(a, &w[nw - 8]);
		transform_16_2(a + 32, &w[nw - 32]);
		transform_16(a + 64, &w[nw - 8]);
		transform_16(a + 96, &w[nw - 8]);
	} else {
		transform_8(a, &w[nw - 16]);
		transform_8_2(a + 16, &w[nw - 16]);
		transform_8(a + 32, &w[nw - 16]);
		transform_8(a + 48, &w[nw - 16]);
	}
}

void transform_leaves_2(int n, float *a, int nw, float *w)
{
	if (n == 128) {
		transform_16(a, &w[nw - 8]);
		transform_16_2(a + 32, &w[nw - 32]);
		transform_16(a + 64, &w[nw - 8]);
		transform_16_2(a + 96, &w[nw - 32]);
	} else {
		transform_8(a, &w[nw - 16]);
		transform_8_2(a + 16, &w[nw - 16]);
		transform_8(a + 32, &w[nw - 16]);
		transform_8_2(a + 48, &w[nw - 16]);
	}
}
